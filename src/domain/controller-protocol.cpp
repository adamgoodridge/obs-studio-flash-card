#include "controller-protocol.hpp"

#include <QJsonValue>
#include <QStringList>

namespace {
bool exactInteger(const QJsonValue &value, int *integer)
{
	if (!value.isDouble())
		return false;
	int converted = value.toInt();
	if (value.toDouble() != double(converted))
		return false;
	*integer = converted;
	return true;
}

bool onlyKeys(const QJsonObject &root, const QStringList &allowed)
{
	for (auto it = root.begin(); it != root.end(); ++it) {
		if (!allowed.contains(it.key()))
			return false;
	}
	return true;
}

bool fail(const QString &code, const QString &message, QString *errorCode,
	  QString *error)
{
	*errorCode = code;
	*error = message;
	return false;
}
}

bool ControllerProtocol::parseCommand(const QJsonObject &root,
				     Command *command, QString *errorCode,
				     QString *error)
{
	int version;
	if (!exactInteger(root["protocolVersion"], &version)) {
		return fail("invalid-command",
			    "protocolVersion must be an integer", errorCode,
			    error);
	}
	if (version != Version) {
		return fail("version-mismatch",
			    "unsupported controller protocol version",
			    errorCode, error);
	}
	if (!root["type"].isString())
		return fail("invalid-command", "type must be a string",
			    errorCode, error);

	QString type = root["type"].toString();
	if (type == "select-card") {
		if (!onlyKeys(root, {"protocolVersion", "type", "cardIndex"}) ||
		    !exactInteger(root["cardIndex"], &command->index) ||
		    command->index < 0) {
			return fail("invalid-command",
				    "select-card requires a nonnegative cardIndex",
				    errorCode, error);
		}
		command->type = CommandType::SelectCard;
	} else if (type == "set-page") {
		if (!onlyKeys(root, {"protocolVersion", "type", "page"}) ||
		    !exactInteger(root["page"], &command->index) ||
		    command->index < 0) {
			return fail("invalid-command",
				    "set-page requires a nonnegative page",
				    errorCode, error);
		}
		command->type = CommandType::SetPage;
	} else if (type == "set-speak-on-select") {
		if (!onlyKeys(root, {"protocolVersion", "type", "enabled"}) ||
		    !root["enabled"].isBool()) {
			return fail("invalid-command",
				    "set-speak-on-select requires a boolean enabled",
				    errorCode, error);
		}
		command->type = CommandType::SetSpeakOnSelect;
		command->enabled = root["enabled"].toBool();
	} else if (type == "play-selected") {
		if (!onlyKeys(root, {"protocolVersion", "type"})) {
			return fail("invalid-command",
				    "play-selected does not accept fields",
				    errorCode, error);
		}
		command->type = CommandType::PlaySelected;
	} else if (type == "stop-speech") {
		if (!onlyKeys(root, {"protocolVersion", "type"})) {
			return fail("invalid-command",
				    "stop-speech does not accept fields",
				    errorCode, error);
		}
		command->type = CommandType::StopSpeech;
	} else {
		return fail("invalid-command", "unknown command type",
			    errorCode, error);
	}
	return true;
}

QJsonObject ControllerProtocol::snapshotMessage(const QJsonObject &state)
{
	return {{"protocolVersion", Version},
		{"type", "snapshot"},
		{"state", state}};
}

QJsonObject ControllerProtocol::successMessage()
{
	return {{"protocolVersion", Version},
		{"type", "command-accepted"}};
}

QJsonObject ControllerProtocol::errorMessage(const QString &code,
					     const QString &message)
{
	return {{"protocolVersion", Version},
		{"type", "error"},
		{"error", QJsonObject{{"code", code},
				      {"message", message}}}};
}
