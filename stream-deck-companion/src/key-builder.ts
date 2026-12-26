import { buildKeys } from "@adamgoodridge/stream-deck-key-builder";
import {
	CARDS_PER_PAGE,
	ConnectionState,
	KeyRole,
	XL_COLUMNS,
	XL_KEY_COUNT,
	type Connection,
	type ControllerState,
	type KeyView,
} from "./model.ts";
import { applyKeyTitles } from "./key-title.ts";

const KEY_ROLES: readonly KeyView["role"][] = [
	KeyRole.Back,
	...Array<KeyView["role"]>(CARDS_PER_PAGE).fill(KeyRole.Card),
	KeyRole.Previous,
	KeyRole.Next,
	KeyRole.SpeakOnSelect,
	KeyRole.Play,
];

const KEY_INDEX = {
	back: KEY_ROLES.indexOf(KeyRole.Back),
	previous: KEY_ROLES.indexOf(KeyRole.Previous),
	next: KEY_ROLES.indexOf(KeyRole.Next),
	speakOnSelect: KEY_ROLES.indexOf(KeyRole.SpeakOnSelect),
	play: KEY_ROLES.indexOf(KeyRole.Play),
};

export function keyRole(index: number): KeyView["role"] {
	const role = Number.isInteger(index) ? KEY_ROLES[index] : undefined;
	if (role === undefined)
		throw new RangeError("Stream Deck XL key index must be from 0 to 31");
	return role;
}

export function isXlLayout(size?: { columns: number; rows: number }): boolean {
	return size?.columns === XL_COLUMNS && size?.rows === 4;
}

export class KeyBuilder {
	readonly #supported: boolean;
	readonly #connection: Connection;

	constructor(options?: {
		size?: { columns: number; rows: number };
		connection?: Connection;
	}) {
		this.#supported = isXlLayout(options?.size);
		this.#connection = options?.connection ?? { status: ConnectionState.Offline };
	}

	build(): KeyView[] {
		const keys: KeyView[] = buildKeys({ columns: XL_COLUMNS, rows: XL_KEY_COUNT / XL_COLUMNS }, (index) => ({
			index,
			role: keyRole(index),
			title: "",
			image: "blank",
			enabled: false,
			selected: false,
		}));

		if (!this.#supported) {
			for (const key of keys)
				key.image = "unavailable";
		} else {
			keys[KEY_INDEX.back].image = "back";
			keys[KEY_INDEX.back].enabled = true;
			if (this.#connection.status === ConnectionState.Ready) {
				this.#buildCards(keys, this.#connection.state);
				this.#buildControls(keys, this.#connection.state);
			} else {
				keys[KEY_INDEX.speakOnSelect].image = "offline";
			}
		}
		return applyKeyTitles(keys, this.#connection, this.#supported);
	}

	#buildCards(keys: KeyView[], state: ControllerState): void {
		const pageStart = state.page * CARDS_PER_PAGE;
		for (let slot = 0; slot < CARDS_PER_PAGE; slot++) {
			const key = keys[slot + 1];
			const cardIndex = pageStart + slot;
			const card = state.cards[cardIndex];
			if (!card) continue;
			key.selected = cardIndex === state.selectedCardIndex;
			key.image = key.selected
				? (state.speechActive === true ? "card-selected" : "card-stopped")
				: "card";
			key.enabled = true;
			key.cardIndex = cardIndex;
		}
	}

	#buildControls(keys: KeyView[], state: ControllerState): void {
		const previous = keys[KEY_INDEX.previous];
		previous.enabled = state.page > 0;
		previous.image = previous.enabled ? "previous" : "previous-disabled";

		const next = keys[KEY_INDEX.next];
		next.enabled = state.page + 1 < state.pageCount;
		next.image = next.enabled ? "next" : "next-disabled";

		const speak = keys[KEY_INDEX.speakOnSelect];
		speak.image = state.speakOnSelect ? "speak-on" : "speak-off";
		speak.enabled = true;

		const selected = state.cards[state.selectedCardIndex];
		const play = keys[KEY_INDEX.play];
		const speaking = state.speechActive === true;
		play.enabled = speaking || Boolean(selected?.spokenText);
		play.image = speaking ? "stop" : play.enabled ? "play" : "play-disabled";
	}
}

export function pageForSelection(selectedCardIndex: number): number {
	return selectedCardIndex < 0
		? 0
		: Math.floor(selectedCardIndex / CARDS_PER_PAGE);
}
