import {
	CARDS_PER_PAGE,
	ConnectionState,
	PROTOCOL_VERSION,
	type Connection,
	type ControllerState,
} from "./model.ts";

function isRecord(value: unknown): value is Record<string, unknown> {
	return value !== null && typeof value === "object" && !Array.isArray(value);
}

export function normalizeSnapshot(message: unknown): Connection {
	if (isRecord(message) && message.type === "error" &&
	    isRecord(message.error) && message.error.code === "version-mismatch")
		return { status: ConnectionState.VersionMismatch };
	if (!isRecord(message) || message.protocolVersion !== PROTOCOL_VERSION)
		return { status: ConnectionState.VersionMismatch };
	if (message?.type !== "snapshot" || !isSnapshotState(message.state))
		return { status: ConnectionState.Offline };
	return { status: ConnectionState.Ready, state: message.state };
}

function isSnapshotState(state: unknown): state is ControllerState {
	return isRecord(state) &&
		Array.isArray(state.cards) &&
		state.cards.every(isRecord) &&
		typeof state.selectedCardIndex === "number" &&
		Number.isInteger(state.selectedCardIndex) &&
		typeof state.page === "number" && Number.isInteger(state.page) &&
		typeof state.pageCount === "number" && Number.isInteger(state.pageCount) &&
		typeof state.cardsPerPage === "number" && Number.isInteger(state.cardsPerPage) &&
		state.cardsPerPage === CARDS_PER_PAGE &&
		typeof state.speakOnSelect === "boolean" &&
		(state.speechActive === undefined ||
		 typeof state.speechActive === "boolean");
}

export function applySnapshot(current: Connection | undefined, snapshot: unknown): Connection {
	const normalized = normalizeSnapshot(snapshot);
	if (normalized.status !== ConnectionState.Ready)
		return normalized;
	return normalized;
}
