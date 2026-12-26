import assert from "node:assert/strict";
import { EventEmitter, once } from "node:events";
import test from "node:test";

import { ConnectionState } from "../src/model.ts";
import { ObsClient } from "../src/obs-client.ts";

class FakeSocket extends EventEmitter {
	#writes = [];

	setEncoding() {}

	connect() {
		queueMicrotask(() => this.emit("connect"));
	}

	destroy() {
		queueMicrotask(() => this.emit("close"));
	}

	write(value) {
		this.#writes.push(value.toString());
		return true;
	}

	receive(message) {
		this.emit("data", `${JSON.stringify(message)}\n`);
	}

	writes() {
		return this.#writes;
	}
}

const snapshot = {
	protocolVersion: 2,
	type: "snapshot",
	state: {
		collection: { kind: "common", name: "Common" },
		cards: [{
			id: "alpha",
			cardText: "Question",
			spokenText: "Answer",
		}],
		selectedCardIndex: 0,
		page: 0,
		pageCount: 1,
		cardsPerPage: 27,
		speakOnSelect: true,
		speechActive: false,
	},
};

test("select command travels from ready companion to OBS", async () => {
	const socket = new FakeSocket();
	const client = new ObsClient({ socketFactory: () => socket });
	const states = [];
	client.on("state", (state) => states.push(state));
	client.start();
	await new Promise((resolve) => queueMicrotask(resolve));

	assert.equal(client.send({
		protocolVersion: 2,
		type: "select-card",
		cardIndex: 0,
	}), false);

	socket.receive(snapshot);
	assert.equal(states.at(-1).status, ConnectionState.Ready);
	assert.equal(client.send({
		protocolVersion: 2,
		type: "select-card",
		cardIndex: 0,
	}), true);
	assert.deepEqual(JSON.parse(socket.writes().at(-1)), {
		protocolVersion: 2,
		type: "select-card",
		cardIndex: 0,
	});

	socket.receive({
		protocolVersion: 2,
		type: "command-accepted",
	});
	assert.equal(states.at(-1).status, ConnectionState.Ready);
	client.stop();
});

test("version mismatch closes the socket and blocks commands", async (t) => {
	const socket = new FakeSocket();
	const client = new ObsClient({
		retryDelay: 60_000,
		socketFactory: () => socket,
	});
	const states = [];
	t.after(() => client.stop());
	client.on("state", (state) => states.push(state));
	client.start();
	await new Promise((resolve) => queueMicrotask(resolve));
	socket.receive({
		protocolVersion: 1,
		type: "snapshot",
		state: snapshot.state,
	});
	await new Promise((resolve) => queueMicrotask(resolve));
	assert.equal(states.at(-1).status, ConnectionState.VersionMismatch);
	assert.equal(client.send({
		protocolVersion: 2,
		type: "select-card",
		cardIndex: 0,
	}), false);
	client.stop();
});

test("a mismatch remains visible during reconnect until a valid snapshot arrives", async (t) => {
	const sockets = [];
	const client = new ObsClient({
		retryDelay: 1,
		socketFactory: () => {
			const socket = new FakeSocket();
			sockets.push(socket);
			return socket;
		},
	});
	t.after(() => client.stop());
	const states = [];
	client.on("state", (state) => states.push(state));
	client.start();
	await once(client, "connect");

	const reconnected = once(client, "connect");
	sockets[0].receive({ ...snapshot, protocolVersion: 1 });
	await reconnected;
	assert.equal(states.at(-1).status, ConnectionState.VersionMismatch);

	sockets[1].receive(snapshot);
	assert.equal(states.at(-1).status, ConnectionState.Ready);
	sockets[1].destroy();
	await new Promise((resolve) => queueMicrotask(resolve));
	assert.equal(states.at(-1).status, ConnectionState.Offline);
});
