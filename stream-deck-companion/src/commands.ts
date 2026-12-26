import {
	ConnectionState,
	KeyRole,
	PROTOCOL_VERSION,
	type Connection,
	type ControllerCommand,
	type KeyView,
} from "./model.ts";

function canHandleKey(
	key: KeyView,
	connection: Connection,
	role: KeyView["role"],
): connection is Extract<Connection, { status: typeof ConnectionState.Ready }> {
	return connection?.status === ConnectionState.Ready &&
		Boolean(key?.enabled) && key.role === role;
}

export function cardSelectionCommand(key: KeyView, connection: Connection): ControllerCommand | null {
	if (!canHandleKey(key, connection, KeyRole.Card) ||
	    typeof key.cardIndex !== "number" || !Number.isInteger(key.cardIndex))
		return null;
	return {
		protocolVersion: PROTOCOL_VERSION,
		type: "select-card",
		cardIndex: key.cardIndex,
	};
}

export function playCommand(key: KeyView, connection: Connection): ControllerCommand | null {
	if (!canHandleKey(key, connection, KeyRole.Play))
		return null;
	return {
		protocolVersion: PROTOCOL_VERSION,
		type: connection.state?.speechActive === true
			? "stop-speech"
			: "play-selected",
	};
}

export function speakOnSelectCommand(key: KeyView, connection: Connection): ControllerCommand | null {
	if (!canHandleKey(key, connection, KeyRole.SpeakOnSelect) ||
	    typeof connection.state?.speakOnSelect !== "boolean")
		return null;
	return {
		protocolVersion: PROTOCOL_VERSION,
		type: "set-speak-on-select",
		enabled: !connection.state.speakOnSelect,
	};
}
