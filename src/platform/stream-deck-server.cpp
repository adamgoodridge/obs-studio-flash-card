#include "stream-deck-server.hpp"

#include <QHostAddress>
#include <QJsonDocument>
#include <QTcpServer>
#include <QTcpSocket>
#include <utility>

StreamDeckServer::StreamDeckServer(QObject *parent)
	: QObject(parent),
	  server(new QTcpServer(this))
{
	connect(server, &QTcpServer::newConnection,
		this, &StreamDeckServer::acceptConnection);
}

StreamDeckServer::~StreamDeckServer()
{
	if (client)
		client->disconnectFromHost();
}

void StreamDeckServer::setSnapshotProvider(SnapshotProvider provider)
{
	snapshotProvider = std::move(provider);
}

void StreamDeckServer::setCommandHandler(CommandHandler handler)
{
	commandHandler = std::move(handler);
}

bool StreamDeckServer::start(quint16 port)
{
	return server->listen(QHostAddress::LocalHost, port);
}

quint16 StreamDeckServer::port() const
{
	return server->serverPort();
}

QString StreamDeckServer::errorString() const
{
	return server->errorString();
}

void StreamDeckServer::broadcastSnapshot()
{
	if (client && snapshotProvider)
		send(ControllerProtocol::snapshotMessage(snapshotProvider()));
}

void StreamDeckServer::acceptConnection()
{
	QTcpSocket *incoming = server->nextPendingConnection();
	if (!incoming)
		return;
	if (client) {
		QTcpSocket *previous = client;
		client = nullptr;
		previous->abort();
		previous->deleteLater();
	}
	client = incoming;
	inputBuffer.clear();
	connect(client, &QTcpSocket::readyRead,
		this, &StreamDeckServer::readMessages);
	connect(client, &QTcpSocket::disconnected, this, [this, incoming]() {
		incoming->deleteLater();
		if (client == incoming) {
			client = nullptr;
			inputBuffer.clear();
		}
	});
	if (!snapshotProvider || !commandHandler) {
		incoming->write(QJsonDocument(
			ControllerProtocol::errorMessage(
				"unavailable",
				"controller state is not available"))
			.toJson(QJsonDocument::Compact) + '\n');
		incoming->disconnectFromHost();
		return;
	}
	send(ControllerProtocol::snapshotMessage(snapshotProvider()));
}

void StreamDeckServer::readMessages()
{
	inputBuffer.append(client->readAll());
	while (true) {
		int newline = inputBuffer.indexOf('\n');
		if (newline < 0)
			return;
		QByteArray message = inputBuffer.left(newline);
		inputBuffer.remove(0, newline + 1);
		handleMessage(message);
	}
}

void StreamDeckServer::handleMessage(const QByteArray &message)
{
	QJsonParseError parseError;
	QJsonDocument document =
		QJsonDocument::fromJson(message, &parseError);
	if (parseError.error != QJsonParseError::NoError ||
	    !document.isObject()) {
		send(ControllerProtocol::errorMessage(
			"invalid-json", "message must be a JSON object"));
		return;
	}

	ControllerProtocol::Command command;
	QString errorCode;
	QString error;
	if (!ControllerProtocol::parseCommand(
		    document.object(), &command, &errorCode, &error)) {
		send(ControllerProtocol::errorMessage(errorCode, error));
		return;
	}
	if (!commandHandler || !commandHandler(command, &error)) {
		send(ControllerProtocol::errorMessage(
			"invalid-command",
			error.isEmpty() ? "command was not applied" : error));
		return;
	}
	send(ControllerProtocol::successMessage());
	broadcastSnapshot();
}

void StreamDeckServer::send(const QJsonObject &message)
{
	QJsonDocument document(message);
	client->write(document.toJson(QJsonDocument::Compact));
	client->write("\n");
	client->flush();
}
