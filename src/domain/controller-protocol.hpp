#pragma once

#include <QJsonObject>
#include <QString>
#include <QtGlobal>

namespace ControllerProtocol {
inline constexpr int Version = 2;
inline constexpr int CardsPerPage = 27;
inline constexpr quint16 DefaultPort = 32123;

enum class CommandType {
	SelectCard,
	SetPage,
	SetSpeakOnSelect,
	PlaySelected,
	StopSpeech,
};

struct Command {
	CommandType type = CommandType::SelectCard;
	int index = 0;
	bool enabled = false;
};

bool parseCommand(const QJsonObject &root, Command *command,
		  QString *errorCode, QString *error);
QJsonObject snapshotMessage(const QJsonObject &state);
QJsonObject successMessage();
QJsonObject errorMessage(const QString &code, const QString &message);
}
