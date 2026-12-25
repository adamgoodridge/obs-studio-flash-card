import type { Connection, KeyView } from "./model.ts";

const TEXT_WIDTH = 128;
const TEXT_HEIGHT = 120;
export const TITLE_LINE_HEIGHT = 1.12;
const MAX_FONT_SIZE = Math.floor(TEXT_HEIGHT / TITLE_LINE_HEIGHT);
const MIN_UNBROKEN_FONT_SIZE = 16;
const SPACE_WIDTH = 0.35;
const segmenter = new Intl.Segmenter(undefined, { granularity: "grapheme" });

type Glyph = { text: string; width: number };

export function applyKeyTitles(
	keys: KeyView[],
	connection: Connection,
	supported: boolean,
): KeyView[] {
	for (const key of keys)
		key.title = keyTitle(key, connection, supported);
	return keys;
}

function keyTitle(key: KeyView, connection: Connection, supported: boolean): string {
	if (!supported)
		return key.index === 0 ? "Unsupported\nlayout" : "";
	if (key.role === "back")
		return "Back";
	if (connection.status !== "ready") {
		if (key.role !== "speak-on-select") return "";
		return connection.status === "version-mismatch"
			? "Protocol\nmismatch" : "OBS\noffline";
	}

	const state = connection.state;
	switch (key.role) {
	case "card":
		return key.cardIndex === undefined
			? "" : truncateCardText(state.cards[key.cardIndex]?.cardText);
	case "previous":
		return "Previous";
	case "next":
		return "Next";
	case "speak-on-select":
		return state.speakOnSelect ? "Speak on\nSelect: On" : "Speak on\nSelect: Off";
	case "play":
		return state.speechActive === true ? "Stop" : "Play";
	default:
		return "";
	}
}

export function truncateCardText(text: unknown, limit = 48): string {
	const collapsed = String(text ?? "").replace(/\s+/g, " ").trim();
	if (collapsed.length <= limit) return collapsed;
	return `${collapsed.slice(0, Math.max(0, limit - 1)).trimEnd()}…`;
}

export function layoutTitle(title: string): { fontSize: number; lines: string[] } {
	const paragraphs = String(title ?? "").split("\n").map((paragraph) =>
		paragraph.trim().split(/\s+/).filter(Boolean).map((word) =>
			Array.from(segmenter.segment(word), ({ segment }) => ({
				text: segment,
				width: glyphWidth(segment),
			}))));
	const unbroken = fitTitle(paragraphs, false, MIN_UNBROKEN_FONT_SIZE, MAX_FONT_SIZE);
	if (unbroken) return unbroken;
	const wrapped = fitTitle(paragraphs, true, 1, MAX_FONT_SIZE);
	if (wrapped) return wrapped;

	for (let fontSize = 0.5; fontSize > 0; fontSize /= 2) {
		const lines = wrapTitle(paragraphs, TEXT_WIDTH / fontSize, true);
		if (lines && lines.length * fontSize * TITLE_LINE_HEIGHT <= TEXT_HEIGHT)
			return { fontSize, lines };
	}
	throw new Error("Unable to fit title within the key");
}

function fitTitle(
	paragraphs: Glyph[][][],
	allowSplit: boolean,
	minimum: number,
	maximum: number,
): { fontSize: number; lines: string[] } | undefined {
	for (let fontSize = maximum; fontSize >= minimum; fontSize--) {
		const lines = wrapTitle(paragraphs, TEXT_WIDTH / fontSize, allowSplit);
		if (lines && lines.length * fontSize * TITLE_LINE_HEIGHT <= TEXT_HEIGHT)
			return { fontSize, lines };
	}
	return undefined;
}

function glyphWidth(glyph: string): number {
	if (glyph.length !== 1 || glyph.charCodeAt(0) > 127) return 1.15;
	if ("ilI|!'.,:;`".includes(glyph)) return 0.32;
	if ("frt()[]{}\"".includes(glyph)) return 0.42;
	if ("mw".includes(glyph)) return 0.9;
	if ("MW@%".includes(glyph)) return 1.08;
	if (/[A-Z]/.test(glyph)) return 0.78;
	if (/[a-z0-9]/.test(glyph)) return 0.62;
	return 0.75;
}

function wrapTitle(
	paragraphs: Glyph[][][],
	maxWidth: number,
	allowSplit: boolean,
): string[] | undefined {
	const lines: string[] = [];
	for (const words of paragraphs) {
		const wrapped = wrapParagraph(words, maxWidth, allowSplit);
		if (!wrapped) return undefined;
		lines.push(...wrapped);
	}
	return lines;
}

function wrapParagraph(
	words: Glyph[][],
	maxWidth: number,
	allowSplit: boolean,
): string[] | undefined {
	const lines: string[] = [];
	let line = "";
	let width = 0;

	for (const word of words) {
		const wordWidth = word.reduce((sum, glyph) => sum + glyph.width, 0);
		if (!allowSplit && wordWidth > maxWidth) return undefined;
		if (line && width + SPACE_WIDTH + wordWidth > maxWidth) {
			lines.push(line);
			line = "";
			width = 0;
		}
		if (line) {
			line += " ";
			width += SPACE_WIDTH;
		}
		for (const glyph of word) {
			if (glyph.width > maxWidth) return undefined;
			if (width + glyph.width > maxWidth) {
				lines.push(line);
				line = "";
				width = 0;
			}
			line += glyph.text;
			width += glyph.width;
		}
	}
	if (line) lines.push(line);
	return lines;
}
