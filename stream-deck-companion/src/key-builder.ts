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

export function keyRole(index: number): KeyView["role"] {
	if (index === 0) return KeyRole.Back;
	if (index <= CARDS_PER_PAGE) return KeyRole.Card;
	if (index === 28) return KeyRole.Previous;
	if (index === 29) return KeyRole.Next;
	if (index === 30) return KeyRole.SpeakOnSelect;
	if (index === 31) return KeyRole.Play;
	throw new RangeError("Stream Deck XL key index must be from 0 to 31");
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
			keys[0].image = "back";
			keys[0].enabled = true;
			if (this.#connection.status === ConnectionState.Ready) {
				this.#buildCards(keys, this.#connection.state);
				this.#buildControls(keys, this.#connection.state);
			} else {
				keys[30].image = "offline";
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
			key.image = cardIndex === state.selectedCardIndex
				? (state.speechActive === true ? "card-selected" : "card-stopped")
				: "card";
			key.enabled = true;
			key.selected = cardIndex === state.selectedCardIndex;
			key.cardIndex = cardIndex;
		}
	}

	#buildControls(keys: KeyView[], state: ControllerState): void {
		const previous = keys[28];
		previous.image = state.page > 0 ? "previous" : "previous-disabled";
		previous.enabled = state.page > 0;

		const next = keys[29];
		next.image = state.page + 1 < state.pageCount
			? "next"
			: "next-disabled";
		next.enabled = state.page + 1 < state.pageCount;

		const speak = keys[30];
		speak.image = state.speakOnSelect ? "speak-on" : "speak-off";
		speak.enabled = true;

		const selected = state.cards[state.selectedCardIndex];
		const play = keys[31];
		const speaking = state.speechActive === true;
		play.image = speaking ? "stop" : selected?.spokenText ? "play" : "play-disabled";
		play.enabled = speaking || Boolean(selected?.spokenText);
	}
}

export function pageForSelection(selectedCardIndex: number): number {
	return selectedCardIndex < 0
		? 0
		: Math.floor(selectedCardIndex / CARDS_PER_PAGE);
}
