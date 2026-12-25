import streamDeck, {
	action,
	SingletonAction,
	type KeyDownEvent,
	type WillAppearEvent,
	type KeyAction,
} from "@elgato/streamdeck";
import type { JsonObject } from "@elgato/utils";
import { keyIndex } from "@adamgoodridge/stream-deck-key-builder";

import { ObsClient } from "./obs-client.ts";
import {
	cardSelectionCommand,
	playCommand,
	speakOnSelectCommand,
} from "./commands.ts";
import { KeyBuilder } from "./key-builder.ts";
import {
	ConnectionState,
	XL_COLUMNS,
	type Connection,
	type KeyView,
} from "./model.ts";
import { keyImage } from "./key-image.ts";

const client = new ObsClient();
let connection: Connection = { status: ConnectionState.Offline };

@action({ UUID: "net.adamgoodrige.obs-flash-card.mirror" })
class MirrorAction extends SingletonAction {
	override onWillAppear(ev: WillAppearEvent): void {
		if (!ev.action.isKey()) return;
		renderAction(ev.action);
	}

	override onKeyDown(ev: KeyDownEvent): void {
		if (!ev.action.isKey()) return;
		const key = renderedKey(ev.action);
		if (!key) return;
		const command = cardSelectionCommand(key, connection) ??
			playCommand(key, connection) ??
			speakOnSelectCommand(key, connection);
		if (command && !client.send(command)) {
			connection = { status: ConnectionState.Offline };
			this.renderAll();
		}
	}

	renderAll(): void {
		for (const visible of this.actions) {
			if (visible.isKey()) renderAction(visible);
		}
	}
}

const mirror = new MirrorAction();

function coordinateIndex(action: KeyAction<JsonObject>): number {
	return keyIndex({ columns: XL_COLUMNS, rows: 4 }, action.coordinates);
}

function renderedKey(action: KeyAction<JsonObject>): KeyView | undefined {
	const keys = new KeyBuilder({ size: action.device.size, connection }).build();
	return keys[coordinateIndex(action)];
}

async function renderAction(
	key: KeyAction<JsonObject>,
): Promise<void> {
	const keys = new KeyBuilder({
		size: key.device.size,
		connection,
	}).build();
	const view = keys[coordinateIndex(key)];
	if (!view) return;
	await Promise.all([
		key.setTitle(""),
		key.setImage(keyImage(view)),
	]);
}

client.on("state", (next: Connection) => {
	connection = next;
	mirror.renderAll();
});
streamDeck.actions.registerAction(mirror);
streamDeck.devices.onDeviceDidConnect(() => mirror.renderAll());
streamDeck.devices.onDeviceDidDisconnect(() => mirror.renderAll());
streamDeck.devices.onDeviceDidChange(() => {
	mirror.renderAll();
});
streamDeck.connect();
client.start();
