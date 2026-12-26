export const XL_KEY_COUNT = 32;
export const XL_COLUMNS = 8;
export const CARDS_PER_PAGE = 27;
export const PROTOCOL_VERSION = 2;

export const KeyRole = Object.freeze({
	Back: "back",
	Card: "card",
	Previous: "previous",
	Next: "next",
	SpeakOnSelect: "speak-on-select",
	Play: "play",
});

export const ConnectionState = Object.freeze({
	Offline: "offline",
	UnsupportedLayout: "unsupported-layout",
	VersionMismatch: "version-mismatch",
	Ready: "ready",
});

export type KeyView = {
	index: number;
	role: typeof KeyRole[keyof typeof KeyRole];
	title: string;
	image: string;
	enabled: boolean;
	selected: boolean;
	cardIndex?: number;
};

export type ControllerState = {
	cards: Record<string, unknown>[];
	selectedCardIndex: number;
	page: number;
	pageCount: number;
	cardsPerPage: number;
	speakOnSelect: boolean;
	speechActive?: boolean;
};

export type Connection =
	| { status: typeof ConnectionState.Ready; state: ControllerState }
	| { status: typeof ConnectionState.Offline | typeof ConnectionState.UnsupportedLayout |
		typeof ConnectionState.VersionMismatch };

export type ControllerCommand =
	| { protocolVersion: number; type: "select-card"; cardIndex: number }
	| { protocolVersion: number; type: "play-selected" | "stop-speech" }
	| { protocolVersion: number; type: "set-speak-on-select"; enabled: boolean };
