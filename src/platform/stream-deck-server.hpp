#pragma once

#include "controller-protocol.hpp"

#include <QJsonObject>
#include <QObject>

#include <functional>

class QTcpServer;
class QTcpSocket;

class StreamDeckServer : public QObject {
	Q_OBJECT
public:
	using SnapshotProvider = std::function<QJsonObject()>;
	using CommandHandler = std::function<bool(
		const ControllerProtocol::Command &, QString *)>;

	explicit StreamDeckServer(QObject *parent = nullptr);
	~StreamDeckServer() override;

	void setSnapshotProvider(SnapshotProvider provider);
	void setCommandHandler(CommandHandler handler);
	bool start(quint16 port = ControllerProtocol::DefaultPort);
	quint16 port() const;
	QString errorString() const;
	void broadcastSnapshot();

private:
	void acceptConnection();
	void readMessages();
	void handleMessage(const QByteArray &message);
	void send(const QJsonObject &message);

	QTcpServer *server;
	QTcpSocket *client = nullptr;
	QByteArray inputBuffer;
	SnapshotProvider snapshotProvider;
	CommandHandler commandHandler;
};
