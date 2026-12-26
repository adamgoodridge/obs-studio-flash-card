import assert from "node:assert/strict";
import test from "node:test";

import { CARDS_PER_PAGE, ConnectionState } from "../src/model.ts";
import { cardSelectionCommand, playCommand } from "../src/commands.ts";
import { KeyBuilder, keyRole } from "../src/key-builder.ts";
import { applySnapshot } from "../src/snapshot.ts";
import { truncateCardText } from "../src/key-title.ts";

const xl = { columns: 8, rows: 4 };
const renderKeys = (options) => new KeyBuilder(options).build();

function snapshot(cardCount, selectedCardIndex, page = 0) {
	return {
		protocolVersion: 2,
		type: "snapshot",
		state: {
			collection: { kind: "topic", name: "Test" },
			cards: Array.from({ length: cardCount }, (_, index) => ({
				id: `card-${index}`,
				cardText: `Card ${index}`,
				spokenText: index === selectedCardIndex ? "Speak" : "",
			})),
			selectedCardIndex,
			page,
			pageCount: Math.ceil(cardCount / CARDS_PER_PAGE),
			cardsPerPage: CARDS_PER_PAGE,
			speakOnSelect: true,
			speechActive: false,
		},
	};
}

test("key roles follow the XL layout and reject invalid indexes", () => {
	assert.deepEqual(Array.from({ length: 32 }, (_, index) => keyRole(index)), [
		"back",
		...Array(27).fill("card"),
		"previous",
		"next",
		"speak-on-select",
		"play",
	]);
	for (const index of [-1, 0.5, 27.5, 32, NaN, Infinity]) {
		assert.throws(() => keyRole(index), RangeError);
	}
});

test("renders the 32-key XL layout and selected card", () => {
	const connection = applySnapshot(undefined, snapshot(32, 3));
	const keys = renderKeys({ size: xl, connection });
	assert.equal(keys.length, 32);
	assert.deepEqual(keys.slice(0, 2).map((key) => key.role),
		["back", "card"]);
	assert.equal(keys[4].title, "Card 3");
	assert.equal(keys[4].image, "card-stopped");
	assert.equal(keys[4].selected, true);
	assert.equal(keys[28].role, "previous");
	assert.equal(keys[31].role, "play");
});

test("KeyBuilder produces independent key views on each build", () => {
	const connection = applySnapshot(undefined, snapshot(1, 0));
	const builder = new KeyBuilder({ size: xl, connection });
	const first = builder.build();
	first[1].title = "Changed";
	assert.equal(builder.build()[1].title, "Card 0");
});

test("uses at most 27 cards per page", () => {
	const connection = applySnapshot(undefined, snapshot(54, 30, 1));
	const keys = renderKeys({ size: xl, connection });
	const cards = keys.filter((key) => key.role === "card");
	assert.equal(cards.length, 27);
	assert.equal(cards[0].title, "Card 27");
	assert.equal(cards[0].enabled, true);
	assert.equal(cards[3].image, "card-stopped");
});

test("external selection moves the visible page", () => {
	const connection = applySnapshot(undefined, snapshot(60, 54, 2));
	assert.equal(connection.state.page, 2);
	const keys = renderKeys({ size: xl, connection });
	assert.equal(keys[1].cardIndex, 54);
	assert.equal(keys[1].selected, true);
});

test("paging preserves the selected card while showing another page", () => {
	const connection = applySnapshot(undefined, snapshot(60, 0, 1));
	const keys = renderKeys({ size: xl, connection });
	assert.equal(connection.state.selectedCardIndex, 0);
	assert.equal(keys[1].cardIndex, 27);
	assert.equal(keys[1].selected, false);
});

test("unused and boundary controls are disabled", () => {
	const connection = applySnapshot(undefined, snapshot(2, 0));
	const keys = renderKeys({ size: xl, connection });
	assert.equal(keys[3].enabled, false);
	assert.equal(keys[3].title, "");
	assert.equal(keys[28].enabled, false);
	assert.equal(keys[29].enabled, false);
	assert.equal(keys[31].enabled, true);
});

test("empty collection disables card, paging, and play keys", () => {
	const connection = applySnapshot(undefined, snapshot(0, -1));
	const keys = renderKeys({ size: xl, connection });
	assert.equal(keys.filter((key) => key.role === "card")
		.every((key) => !key.enabled), true);
	assert.equal(keys[28].enabled, false);
	assert.equal(keys[29].enabled, false);
	assert.equal(keys[30].enabled, true);
	assert.equal(keys[31].enabled, false);
});

test("offline, unsupported, and mismatched states send no card actions", () => {
	const ready = applySnapshot(undefined, snapshot(2, 0));
	const offline = renderKeys({
		size: xl,
		connection: { status: ConnectionState.Offline },
	});
	const unsupported = renderKeys({ size: { columns: 5, rows: 3 },
		connection: ready });
	const mismatch = applySnapshot(undefined, {
		protocolVersion: 99, type: "snapshot", state: {},
	});
	assert.equal(offline.filter((key) => key.role === "card")
		.every((key) => !key.enabled), true);
	assert.equal(unsupported.every((key) => !key.enabled), true);
	assert.equal(unsupported.filter((key) => key.role === "card")
		.every((key) => !key.enabled), true);
	assert.equal(mismatch.status, ConnectionState.VersionMismatch);
	assert.equal(renderKeys({ size: xl, connection: mismatch })
		.filter((key) => key.role === "card")
		.every((key) => !key.enabled), true);
});

test("malformed snapshot state is treated as offline", () => {
	const invalidState = snapshot(1, 0);
	invalidState.state = null;
	assert.equal(applySnapshot(undefined, invalidState).status,
		ConnectionState.Offline);

	const invalidCard = snapshot(1, 0);
	invalidCard.state.cards = [null];
	assert.equal(applySnapshot(undefined, invalidCard).status,
		ConnectionState.Offline);
});

test("key titles reflect layout, connection, and controller state", () => {
	const unsupported = renderKeys({ size: { columns: 5, rows: 3 } });
	assert.equal(unsupported[0].title, "Unsupported\nlayout");
	assert.equal(unsupported[30].title, "");

	const offline = renderKeys({ size: xl });
	assert.equal(offline[0].title, "Back");
	assert.equal(offline[30].title, "OBS\noffline");
	const mismatch = renderKeys({
		size: xl,
		connection: { status: ConnectionState.VersionMismatch },
	});
	assert.equal(mismatch[30].title, "Protocol\nmismatch");

	const message = snapshot(1, 0);
	message.state.cards[0].cardText = "  Long   card text  ";
	message.state.speakOnSelect = false;
	message.state.speechActive = true;
	const ready = renderKeys({ size: xl, connection: applySnapshot(undefined, message) });
	assert.equal(ready[1].title, "Long card text");
	assert.equal(ready[2].title, "");
	assert.equal(ready[28].title, "Previous");
	assert.equal(ready[29].title, "Next");
	assert.equal(ready[30].title, "Speak on\nSelect: Off");
	assert.equal(ready[31].title, "Stop");
});

test("card text is truncated without adding excess whitespace", () => {
	assert.equal(truncateCardText("  A   short card  "), "A short card");
	assert.equal(truncateCardText("abcdefghijklmnopqrstuvwxyz", 10),
		"abcdefghi…");
});

test("selected Stream Deck card is green while playing and yellow after stop", () => {
	const playingMessage = snapshot(1, 0);
	playingMessage.state.speechActive = true;
	const playing = applySnapshot(undefined, playingMessage);
	assert.equal(renderKeys({ size: xl, connection: playing })[1].image,
		"card-selected");

	const stoppedMessage = snapshot(1, 0);
	stoppedMessage.state.speechActive = false;
	const stopped = applySnapshot(undefined, stoppedMessage);
	assert.equal(renderKeys({ size: xl, connection: stopped })[1].image,
		"card-stopped");
});

test("card key selection creates a protocol command only when actionable", () => {
	const connection = applySnapshot(undefined, snapshot(32, 3));
	const keys = renderKeys({ size: xl, connection });
	assert.deepEqual(cardSelectionCommand(keys[4], connection), {
		protocolVersion: 2,
		type: "select-card",
		cardIndex: 3,
	});
	assert.equal(cardSelectionCommand(keys[0], connection), null);
	assert.equal(cardSelectionCommand(keys[4], {
		status: ConnectionState.Offline,
	}), null);
	assert.equal(cardSelectionCommand({
		...keys[4],
		enabled: false,
	}, connection), null);
});

test("play key sends play or stop according to the speech state", () => {
	const spoken = applySnapshot(undefined, snapshot(1, 0));
	const play = renderKeys({ size: xl, connection: spoken })[31];
	assert.deepEqual(playCommand(play, spoken), {
		protocolVersion: 2,
		type: "play-selected",
	});
	assert.equal(play.image, "play");
	assert.equal(play.title, "Play");

	const playingMessage = snapshot(1, 0);
	playingMessage.state.speechActive = true;
	const playing = applySnapshot(undefined, playingMessage);
	const stop = renderKeys({ size: xl, connection: playing })[31];
	assert.equal(stop.title, "Stop");
	assert.equal(stop.enabled, true);
	assert.deepEqual(playCommand(stop, playing), {
		protocolVersion: 2,
		type: "stop-speech",
	});

	playingMessage.state.cards[0].spokenText = "";
	const playingWithoutSelectedSpeech = applySnapshot(undefined, playingMessage);
	const stopWithoutSelectedSpeech = renderKeys({
		size: xl,
		connection: playingWithoutSelectedSpeech,
	})[31];
	assert.equal(stopWithoutSelectedSpeech.enabled, true);
	assert.equal(playCommand(stopWithoutSelectedSpeech,
		playingWithoutSelectedSpeech).type, "stop-speech");

	const withoutSpeech = snapshot(1, 0);
	withoutSpeech.state.cards[0].spokenText = "";
	const silent = applySnapshot(undefined, withoutSpeech);
	const disabledPlay = renderKeys({ size: xl, connection: silent })[31];
	assert.equal(disabledPlay.enabled, false);
	assert.equal(playCommand(disabledPlay, silent), null);

	const empty = applySnapshot(undefined, snapshot(0, -1));
	assert.equal(playCommand(
		renderKeys({ size: xl, connection: empty })[31], empty), null);
});
