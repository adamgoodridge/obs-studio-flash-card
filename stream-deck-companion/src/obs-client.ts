import net from "node:net";
import { EventEmitter } from "node:events";

import {
	ConnectionState,
	PROTOCOL_VERSION,
	type ControllerCommand,
} from "./model.ts";
import { applySnapshot, normalizeSnapshot } from "./snapshot.ts";

export class ObsClient extends EventEmitter {
	#host;
	#port;
	#socket: net.Socket | undefined;
	#buffer = "";
	#stopped = false;
	#retryTimer: NodeJS.Timeout | undefined;
	#retryDelay;
	#socketFactory;
	#connected = false;
	#ready = false;
	#versionMismatch = false;

	constructor({
		host = "127.0.0.1",
		port = 32123,
		retryDelay = 1500,
		socketFactory = () => new net.Socket(),
	}: {
		host?: string;
		port?: number;
		retryDelay?: number;
		socketFactory?: () => net.Socket;
	} = {}) {
		super();
		this.#host = host;
		this.#port = port;
		this.#retryDelay = retryDelay;
		this.#socketFactory = socketFactory;
	}

	start() {
		this.#stopped = false;
		this.#connect();
	}

	stop() {
		this.#stopped = true;
		clearTimeout(this.#retryTimer);
		this.#socket?.destroy();
	}

	send(message: ControllerCommand) {
		if (!this.#connected || !this.#ready || !this.#socket)
			return false;
		const payload = Buffer.from(`${JSON.stringify(message)}\n`, "utf8");
		return this.#socket.write(payload);
	}

	#connect() {
		if (this.#stopped) return;
		this.#versionMismatch = false;
		const socket = this.#socketFactory();
		this.#socket = socket;
		socket.setEncoding("utf8");
		socket.once("connect", () => {
			this.#connected = true;
			this.#ready = false;
			this.emit("connect");
		});
		socket.on("data", (data) => this.#read(data));
		socket.once("error", () => {});
		socket.once("close", () => {
			if (socket !== this.#socket) return;
			this.#socket = undefined;
			this.#buffer = "";
			this.#connected = false;
			this.#ready = false;
			if (!this.#versionMismatch)
				this.emit("state", { status: ConnectionState.Offline });
			this.#scheduleReconnect();
		});
		socket.connect(this.#port, this.#host);
	}

	#scheduleReconnect() {
		if (this.#stopped) return;
		clearTimeout(this.#retryTimer);
		this.#retryTimer = setTimeout(() => this.#connect(), this.#retryDelay);
	}

	#read(data: string | Buffer) {
		this.#buffer += data;
		let newline;
		while ((newline = this.#buffer.indexOf("\n")) >= 0) {
			const line = this.#buffer.slice(0, newline);
			this.#buffer = this.#buffer.slice(newline + 1);
			if (!line) continue;
			try {
				const message: unknown = JSON.parse(line);
				if (message !== null && typeof message === "object" &&
				    "type" in message && message.type === "command-accepted")
					continue;
				const state = applySnapshot(undefined, message);
				this.#ready = state.status === ConnectionState.Ready;
				this.emit("state", state);
				if (state.status === ConnectionState.VersionMismatch) {
					this.#versionMismatch = true;
					this.#socket?.destroy();
				}
			} catch {
				this.emit("state", { status: ConnectionState.Offline });
			}
		}
	}
}

export function helloMessage() {
	return {
		protocolVersion: PROTOCOL_VERSION,
		type: "resync",
	};
}

export function assertSnapshot(message: unknown) {
	return normalizeSnapshot(message);
}
