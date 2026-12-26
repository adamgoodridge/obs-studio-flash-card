import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { runInNewContext } from "node:vm";

import ts from "typescript";
import * as model from "../src/model.ts";
import * as commandModule from "../src/commands.ts";
import * as keyBuilder from "../src/key-builder.ts";
import * as keyImage from "../src/key-image.ts";
import * as sharedKeyBuilder from "@adamgoodridge/stream-deck-key-builder";

test("pressing Speak on Select sends a command to OBS", () => {
	const commands = [];
	let action;
	let client;

	class ObsClient {
		listeners = {};
		constructor() { client = this; }
		on(event, listener) { this.listeners[event] = listener; }
		send(command) { commands.push(command); return true; }
		start() {}
	}

	const sdk = {
		__esModule: true,
		default: {
			actions: { registerAction(value) { action = value; } },
			devices: {
				onDeviceDidConnect() {},
				onDeviceDidDisconnect() {},
				onDeviceDidChange() {},
			},
			connect() {},
		},
		action: () => (target) => target,
		SingletonAction: class { actions = []; },
	};
	const modules = {
		"@elgato/streamdeck": sdk,
		"@adamgoodridge/stream-deck-key-builder": sharedKeyBuilder,
		"./obs-client.ts": { ObsClient },
		"./model.ts": model,
		"./commands.ts": commandModule,
		"./key-builder.ts": keyBuilder,
		"./key-image.ts": keyImage,
	};
	const source = readFileSync(new URL("../src/plugin.ts", import.meta.url), "utf8");
	const { outputText } = ts.transpileModule(source, {
		compilerOptions: { module: ts.ModuleKind.CommonJS, target: ts.ScriptTarget.ES2022 },
	});
	runInNewContext(outputText, {
		exports: {},
		require(name) {
			assert.ok(Object.hasOwn(modules, name), `unexpected import: ${name}`);
			return modules[name];
		},
	});

	const connection = {
		status: model.ConnectionState.Ready,
		state: {
			cards: [],
			selectedCardIndex: -1,
			page: 0,
			pageCount: 0,
			speakOnSelect: false,
		},
	};
	const event = {
		action: {
			isKey: () => true,
			coordinates: { row: 3, column: 6 },
			device: { size: { rows: 4, columns: 8 } },
		},
	};
	client.listeners.state(connection);
	action.onKeyDown(event);
	assert.deepEqual(commands, [{
		protocolVersion: 2,
		type: "set-speak-on-select",
		enabled: true,
	}]);

	client.listeners.state({
		...connection,
		state: { ...connection.state, speakOnSelect: true },
	});
	action.onKeyDown(event);
	assert.deepEqual(commands[1], {
		protocolVersion: 2,
		type: "set-speak-on-select",
		enabled: false,
	});

	client.listeners.state({ status: model.ConnectionState.Offline });
	action.onKeyDown(event);
	assert.equal(commands.length, 2);

	let title;
	let image;
	const visible = {
		...event.action,
		setTitle(value) { title = value; },
		setImage(value) { image = value; },
	};
	client.listeners.state({ status: model.ConnectionState.VersionMismatch });
	client.listeners.connect?.();
	action.onWillAppear({ action: visible });
	assert.equal(title, "");
	assert.match(decodeURIComponent(image), /Protocol/);
	assert.match(decodeURIComponent(image), /mismatch/);
});
