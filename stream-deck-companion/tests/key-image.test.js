import assert from "node:assert/strict";
import test from "node:test";

import { keyImage } from "../src/key-image.ts";
import { layoutTitle } from "../src/key-title.ts";
import { ConnectionState } from "../src/model.ts";
import { KeyBuilder } from "../src/key-builder.ts";

const renderKeys = (options) => new KeyBuilder(options).build();

test("uses a larger font for short titles than long titles", () => {
	assert.ok(layoutTitle("Play").fontSize >= 24);
	assert.ok(layoutTitle("ai").fontSize >= 90);
	assert.ok(layoutTitle("i").fontSize * 1.12 <= 120);
	assert.ok(layoutTitle("i").fontSize > layoutTitle("Play").fontSize);
	assert.ok(layoutTitle("Play").fontSize > layoutTitle("Previous").fontSize);
	assert.deepEqual(layoutTitle("Play").lines, ["Play"]);
	assert.deepEqual(layoutTitle("Previous").lines, ["Previous"]);
	assert.ok(layoutTitle("A long card prompt with many words to show").fontSize <
		layoutTitle("Play").fontSize);
});

test("wraps titles within the available height and preserves explicit line breaks", () => {
	const title = layoutTitle("Speak\nSelect");
	assert.equal(title.lines.join(""), "SpeakSelect");
	assert.ok(title.lines.length >= 2);

	for (const text of [
		"A long card prompt with many words to show",
		"WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
		"one\ntwo\nthree\nfour\nfive\nsix\nseven\neight",
	]) {
		const layout = layoutTitle(text);
		assert.ok(layout.fontSize * 1.12 * layout.lines.length <= 120);
	}
});

test("breaks extra-long words without inserting spaces", () => {
	const word = "a".repeat(48);
	const title = layoutTitle(word);
	assert.equal(title.lines.join(""), word);
	assert.ok(title.lines.length > 1);
	const emoji = "👨‍👩‍👧‍👦".repeat(12);
	const emojiLines = layoutTitle(emoji).lines;
	assert.equal(emojiLines.join(""), emoji);
	assert.ok(emojiLines.every((line) => /^(👨‍👩‍👧‍👦)+$/u.test(line)));
});

test("renders scaled multiline titles as escaped SVG", () => {
	const image = decodeURIComponent(keyImage({
		title: "A & B",
		image: "card",
	}));
	assert.match(image, new RegExp(`font-size="${layoutTitle("A & B").fontSize}"`));
	assert.match(image, /&amp;/);
});

test("multiline key text uses separately positioned SVG text elements", () => {
	const image = decodeURIComponent(keyImage({
		title: "Speak on\nSelect: On",
		image: "card",
	}));
	const lines = [...image.matchAll(/<text\b[^>]*\by="([\d.]+)"[^>]*>([^<]*)<\/text>/g)];
	assert.equal(lines.map((line) => line[2]).join(" "), "Speak on Select: On");
	assert.ok(lines.length >= 2);
	assert.ok(lines.every((line, index) =>
		index === 0 || Number(line[1]) > Number(lines[index - 1][1])));
});

test("keys on the same Deck render their own text size", () => {
	const connection = {
		status: ConnectionState.Ready,
		state: {
			cards: [{ cardText: "i" }, { cardText: "Previous" }],
			selectedCardIndex: 0,
			page: 0,
			pageCount: 1,
			speakOnSelect: true,
		},
	};
	const keys = renderKeys({ size: { columns: 8, rows: 4 }, connection });
	const fontSize = (key) => Number(
		decodeURIComponent(keyImage(key)).match(/font-size="([\d.]+)"/)[1],
	);
	assert.ok(fontSize(keys[1]) > fontSize(keys[2]));
});

test("the speaking card has white text on a green background", () => {
	const connection = {
		status: ConnectionState.Ready,
		state: {
			cards: [{ cardText: "Speaking" }, { cardText: "Other" }],
			selectedCardIndex: 0,
			page: 0,
			pageCount: 1,
			speakOnSelect: true,
			speechActive: true,
		},
	};
	const render = () => renderKeys({
		size: { columns: 8, rows: 4 },
		connection,
	});

	const [speaking, other] = render().slice(1, 3);
	const speakingImage = decodeURIComponent(keyImage(speaking));
	assert.match(speakingImage, /<rect[^>]*fill="#16803a"/);
	assert.match(speakingImage, /<text[^>]*fill="#ffffff"/);
	assert.match(decodeURIComponent(keyImage(other)),
		/<rect[^>]*fill="#343a40"/);

	connection.state.speechActive = false;
	assert.match(decodeURIComponent(keyImage(render()[1])),
		/<rect[^>]*fill="#d4a72c"/);
});

test("Speak on Select has a green background only when on", () => {
	const connection = {
		status: ConnectionState.Ready,
		state: {
			cards: [],
			selectedCardIndex: -1,
			page: 0,
			pageCount: 0,
			speakOnSelect: true,
		},
	};
	const render = () => decodeURIComponent(keyImage(renderKeys({
		size: { columns: 8, rows: 4 },
		connection,
	})[30]));

	assert.match(render(), /<rect[^>]*fill="#16803a"/);
	connection.state.speakOnSelect = false;
	assert.match(render(), /<rect[^>]*fill="#243447"/);
});
