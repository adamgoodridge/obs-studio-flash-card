#include "csv-cards.hpp"
#include "collection-registry.hpp"
#include "controller-protocol.hpp"
#include "flash-card-settings-json-validator.hpp"
#include "app-constants.hpp"
#include "stream-deck-server.hpp"

#include <QCoreApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>
#include <QTemporaryFile>

namespace {
bool readContents(const QByteArray &contents, CsvCards *cards, QString *error)
{
	QTemporaryFile file;
	if (!file.open() || file.write(contents) != contents.size())
		return false;
	file.flush();
	return readCsvCards(file.fileName(), cards, error);
}

bool expect(bool condition, const char *message)
{
	if (!condition)
		qCritical() << message;
	return condition;
}

bool testLegacyCsv()
{
	CsvCards cards;
	QString error;
	bool read = readContents(
		"Flash-Card-Text,Text\nQuestion,Answer\n", &cards, &error);
	return expect(read, "legacy CSV should load") &&
	       expect(cards.cardIds == QStringList{QString()},
		      "legacy CSV should have a blank Card ID") &&
	       expect(cards.cardTexts == QStringList{"Question"},
		      "legacy Card Text should load") &&
	       expect(cards.spokenTexts == QStringList{"Answer"},
		      "legacy Spoken Text should load");
}

bool testStableIdSurvivesTextChanges()
{
	CsvCards previous{{"alpha"}, {"Old question"}, {"Old answer"}};
	CsvCards replacement{{"beta", "alpha"}, {"Other", "New question"},
			     {"Other answer", "New answer"}};
	return expect(restoredCardIndex(previous, 0, replacement) == 1,
		      "Card ID should restore selection after text changes");
}

bool testDuplicateIdsAreRejected()
{
	CsvCards cards;
	QString error;
	bool read = readContents(
		"Card-Id,Flash-Card-Text,Text\nsame,One,One answer\n"
		"same,Two,Two answer\n",
		&cards, &error);
	return expect(!read, "duplicate Card IDs should reject the CSV") &&
	       expect(error.contains("Duplicate Card-Id"),
		      "duplicate Card IDs should report a useful error");
}

bool testBlankIdsAreAccepted()
{
	CsvCards cards;
	QString error;
	bool read = readContents(
		"Card-Id,Flash-Card-Text,Text\n,One,One answer\n,Two,Two answer\n",
		&cards, &error);
	return expect(read, "blank Card IDs should be accepted") &&
	       expect(cards.cardIds == QStringList({"", ""}),
		      "blank Card IDs should remain aligned with Cards");
}

bool testOpaqueIdsAreAccepted()
{
	CsvCards cards;
	QString error;
	bool read = readContents(
		"Card-Id,Flash-Card-Text,Text\n"
		"001,Leading zero,Leading answer\n"
		"intro-002,Named ID,Named answer\n"
		"550e8400-e29b-41d4-a716-446655440000,UUID,UUID answer\n",
		&cards, &error);
	QStringList expected{
		"001", "intro-002", "550e8400-e29b-41d4-a716-446655440000"};
	return expect(read, "opaque Card IDs should be accepted") &&
	       expect(cards.cardIds == expected,
		      "opaque Card IDs should be preserved exactly");
}

bool testLegacyDuplicateTie()
{
	CsvCards previous{{"", ""}, {"Same", "Same"}, {"Speech", "Speech"}};
	CsvCards replacement{{"", "", ""}, {"Same", "Same", "Same"},
			      {"Speech", "Speech", "Speech"}};
	return expect(restoredCardIndex(previous, 1, replacement) == 1,
		      "legacy duplicate tie should use the previous position");
}

bool testRemovedCardUsesNearestRow()
{
	CsvCards previous{{"a", "b", "c"}, {"A", "B", "C"}, {"A", "B", "C"}};
	CsvCards replacement{{"a", "c"}, {"A changed", "C changed"},
			      {"A", "C"}};
	return expect(restoredCardIndex(previous, 1, replacement) == 1,
		      "a removed Card should select the nearest remaining row");
}

bool testSelectionsRestorePerCollection()
{
	CollectionRegistry previous;
	previous.commonCardIds = {"common-a", "common-b"};
	previous.commonCardTexts = {"Common A", "Common B"};
	previous.commonSpokenTexts = {"A", "B"};
	previous.commonSelectedIndex = 1;
	previous.activeKind = "topic";
	previous.activeTopic = "Science";
	TopicCollection science{
		"Science", "science.csv", {"science-a", "science-b"},
		{"A", "B"}, {"A", "B"}, 1};
	TopicCollection history{
		"History", "history.csv", {"history-a", "history-b"},
		{"A", "B"}, {"A", "B"}, 0};
	previous.topics = {science, history};

	CollectionRegistry replacement = previous;
	replacement.commonCardIds = {"common-b", "common-a"};
	replacement.commonCardTexts = {"Common B updated", "Common A"};
	replacement.commonSpokenTexts = {"B updated", "A"};
	replacement.topics[0].cardIds = {"science-b", "science-a"};
	replacement.topics[0].cardTexts = {"B updated", "A"};
	replacement.topics[0].spokenTexts = {"B updated", "A"};
	replacement.topics[1].cardIds = {"history-b"};
	replacement.topics[1].cardTexts = {"B"};
	replacement.topics[1].spokenTexts = {"B"};

	restoreCollectionSelections(&replacement, previous);
	return expect(replacement.commonSelectedIndex == 0,
		      "Common Collection selection should restore by Card ID") &&
	       expect(replacement.topics[0].selectedIndex == 0,
		      "active Topic selection should restore by Card ID") &&
	       expect(replacement.topics[1].selectedIndex == 0,
		      "inactive Topic selection should restore independently") &&
	       expect(activeCollectionSelectedIndex(replacement) == 0,
		      "active Topic selection should be exposed as current");
}

bool testSelectionWritesToActiveCollectionOnly()
{
	CollectionRegistry registry;
	registry.commonSelectedIndex = 1;
	TopicCollection topic{
		"Science", "science.csv", {}, {}, {}, 2};
	registry.topics = {topic};
	registry.activeKind = "topic";
	registry.activeTopic = "Science";

	setActiveCollectionSelectedIndex(&registry, 0);
	return expect(registry.commonSelectedIndex == 1,
		      "Topic selection should not overwrite Common selection") &&
	       expect(registry.topics[0].selectedIndex == 0,
		      "active Topic should remember its selection");
}

QJsonObject validSettingsProfile()
{
	return {
		{"schemaVersion", AppConstants::SettingsSchemaVersion},
		{"cardWidth", 1280},
		{"cardHeight", 720},
		{"fontSize", 64},
		{"textHex", "#FFFFFF"},
		{"backgroundHex", "#001F3F"},
		{"borderRadius", 24},
		{"cardView", "List"},
		{"speechRate", 180},
		{"voice", ""},
		{"autoplayGap", 1000},
		{"speakOnSelect", true},
	};
}

bool testSettingsProfileSpeakOnSelect()
{
	QJsonObject valid = validSettingsProfile();
	QJsonObject missing = valid;
	missing.remove("speakOnSelect");
	QJsonObject invalid = valid;
	invalid["speakOnSelect"] = 1;
	QJsonObject disabled = valid;
	disabled["speakOnSelect"] = false;
	return expect(validateSettingsJson(valid),
		      "boolean Speak on Select should validate") &&
	       expect(validateSettingsJson(disabled),
		      "disabled Speak on Select should validate") &&
	       expect(!validateSettingsJson(missing),
		      "missing Speak on Select should be invalid") &&
	       expect(!validateSettingsJson(invalid),
		      "non-boolean Speak on Select should be invalid");
}

bool testControllerCommandValidation()
{
	ControllerProtocol::Command command;
	QString code;
	QString error;
	QJsonObject valid{
		{"protocolVersion", ControllerProtocol::Version},
		{"type", "set-speak-on-select"},
		{"enabled", false},
	};
	bool parsed = ControllerProtocol::parseCommand(
		valid, &command, &code, &error);
	QJsonObject invalidVersion = valid;
	invalidVersion["protocolVersion"] = ControllerProtocol::Version + 1;
	QJsonObject invalidValue = valid;
	invalidValue["enabled"] = 0;
	QJsonObject extraValue = valid;
	extraValue["unexpected"] = true;
	QJsonObject play{
		{"protocolVersion", ControllerProtocol::Version},
		{"type", "play-selected"},
	};
	QJsonObject invalidPlay = play;
	invalidPlay["cardIndex"] = 0;
	QJsonObject stop{
		{"protocolVersion", ControllerProtocol::Version},
		{"type", "stop-speech"},
	};
	QJsonObject invalidStop = stop;
	invalidStop["cardIndex"] = 0;
	return expect(parsed &&
			      command.type ==
			      ControllerProtocol::CommandType::SetSpeakOnSelect &&
			      !command.enabled,
		      "valid controller command should parse") &&
	       expect(!ControllerProtocol::parseCommand(
			      invalidVersion, &command, &code, &error) &&
			      code == "version-mismatch",
		      "incompatible protocol versions should be rejected") &&
	       expect(!ControllerProtocol::parseCommand(
			      invalidValue, &command, &code, &error),
		      "non-boolean speech values should be rejected") &&
	       expect(!ControllerProtocol::parseCommand(
			      extraValue, &command, &code, &error),
		      "unknown command fields should be rejected") &&
	       expect(ControllerProtocol::parseCommand(
			      play, &command, &code, &error) &&
			      command.type ==
			      ControllerProtocol::CommandType::PlaySelected,
		      "play-selected command should parse") &&
	       expect(!ControllerProtocol::parseCommand(
			      invalidPlay, &command, &code, &error),
		      "play-selected should reject additional fields") &&
	       expect(ControllerProtocol::parseCommand(
			      stop, &command, &code, &error) &&
			      command.type ==
			      ControllerProtocol::CommandType::StopSpeech,
		      "stop-speech command should parse") &&
	       expect(!ControllerProtocol::parseCommand(
			      invalidStop, &command, &code, &error),
		      "stop-speech should reject additional fields");
}

bool readJsonLine(QTcpSocket &socket, QByteArray *buffer, QJsonObject *root)
{
	QElapsedTimer timeout;
	timeout.start();
	while (buffer->indexOf('\n') < 0) {
		QCoreApplication::processEvents();
		buffer->append(socket.readAll());
		if (timeout.hasExpired(2000))
			return false;
		socket.waitForReadyRead(10);
	}
	int newline = buffer->indexOf('\n');
	QJsonParseError parseError;
	QJsonDocument document = QJsonDocument::fromJson(
		buffer->left(newline), &parseError);
	buffer->remove(0, newline + 1);
	if (parseError.error != QJsonParseError::NoError ||
	    !document.isObject())
		return false;
	*root = document.object();
	return true;
}

bool sendJson(QTcpSocket &socket, const QJsonObject &message)
{
	QByteArray bytes = QJsonDocument(message).toJson(
		QJsonDocument::Compact);
	bytes.append('\n');
	return socket.write(bytes) == bytes.size() && socket.waitForBytesWritten();
}

bool connectClient(QTcpSocket *socket, quint16 port, QByteArray *buffer,
		   QJsonObject *snapshot)
{
	socket->connectToHost(QHostAddress::LocalHost, port);
	return socket->waitForConnected(2000) &&
	       readJsonLine(*socket, buffer, snapshot) &&
	       snapshot->value("type").toString() == "snapshot";
}

bool testControllerReconnectAndValidation()
{
	QJsonObject state{
		{"selectedCardIndex", 0},
		{"page", 0},
		{"cards", QJsonArray{QJsonObject{
			{"id", "alpha"}, {"cardText", "Question"}}}},
	};
	int commandCount = 0;
	StreamDeckServer server;
	server.setSnapshotProvider([&state]() { return state; });
	server.setCommandHandler(
		[&state, &commandCount](
			const ControllerProtocol::Command &command,
			QString *error) {
			if (command.type !=
			    ControllerProtocol::CommandType::SelectCard ||
			    command.index < 0 || command.index >= 1) {
				*error = "cardIndex is outside the collection";
				return false;
			}
			commandCount++;
			state["selectedCardIndex"] = command.index;
			return true;
		});
	if (!expect(server.start(0), "controller server should bind loopback"))
		return false;

	QTcpSocket first;
	QByteArray firstBuffer;
	QJsonObject initial;
	if (!expect(connectClient(
			    &first, server.port(), &firstBuffer, &initial),
		    "controller should send a snapshot on connect") ||
	    !expect(initial["state"].toObject() == state,
		    "connect snapshot should contain complete authority state"))
		return false;

	QJsonObject incompatible{
		{"protocolVersion", ControllerProtocol::Version + 1},
		{"type", "select-card"},
		{"cardIndex", 0},
	};
	QJsonObject invalidResponse;
	if (!expect(sendJson(first, incompatible),
		    "incompatible command should be sent") ||
	    !expect(readJsonLine(first, &firstBuffer, &invalidResponse),
		    "incompatible command should receive a response") ||
	    !expect(invalidResponse["error"].toObject()["code"].toString() ==
			    "version-mismatch",
		    "incompatible command should report version mismatch") ||
	    !expect(commandCount == 0,
		    "incompatible command should not mutate authority state"))
		return false;

	QJsonObject select{
		{"protocolVersion", ControllerProtocol::Version},
		{"type", "select-card"},
		{"cardIndex", 1},
	};
	QJsonObject rangeResponse;
	if (!expect(sendJson(first, select) &&
			    readJsonLine(first, &firstBuffer, &rangeResponse),
		    "out-of-range command should receive a response") ||
	    !expect(rangeResponse["error"].toObject()["code"].toString() ==
			    "invalid-command",
		    "authority should reject an out-of-range Card") ||
	    !expect(commandCount == 0,
		    "out-of-range command should not mutate state"))
		return false;

	select["cardIndex"] = 0;
	QJsonObject accepted;
	QJsonObject updated;
	if (!expect(sendJson(first, select) &&
			    readJsonLine(first, &firstBuffer, &accepted) &&
			    readJsonLine(first, &firstBuffer, &updated),
		    "valid command should receive acknowledgment and snapshot") ||
	    !expect(accepted["type"].toString() == "command-accepted" &&
			    updated["type"].toString() == "snapshot",
		    "valid command should be acknowledged before full state") ||
	    !expect(commandCount == 1,
		    "valid command should update authority state once"))
		return false;

	first.disconnectFromHost();
	if (first.state() != QAbstractSocket::UnconnectedState)
		first.waitForDisconnected(2000);
	QCoreApplication::processEvents();

	QTcpSocket second;
	QByteArray secondBuffer;
	QJsonObject reconnected;
	return expect(connectClient(
			      &second, server.port(), &secondBuffer,
			      &reconnected),
		      "controller should accept reconnect") &&
	       expect(reconnected["state"].toObject() == state,
		      "reconnect should receive a complete fresh snapshot");
}
}

int main(int argc, char **argv)
{
	QCoreApplication application(argc, argv);
	bool success = testLegacyCsv() &&
		       testStableIdSurvivesTextChanges() &&
		       testDuplicateIdsAreRejected() &&
		       testBlankIdsAreAccepted() &&
		       testOpaqueIdsAreAccepted() &&
		       testLegacyDuplicateTie() &&
		       testRemovedCardUsesNearestRow() &&
		       testSelectionsRestorePerCollection() &&
		       testSelectionWritesToActiveCollectionOnly() &&
		       testSettingsProfileSpeakOnSelect() &&
		       testControllerCommandValidation() &&
		       testControllerReconnectAndValidation();
	return success ? 0 : 1;
}
