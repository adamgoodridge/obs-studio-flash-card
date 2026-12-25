import type { KeyView } from "./model.ts";
import { layoutTitle, TITLE_LINE_HEIGHT } from "./key-title.ts";

const IMAGE_SIZE = 144;

const backgrounds: Record<string, string> = {
	"card-selected": "#16803a",
	"card-stopped": "#d4a72c",
	"speak-on": "#16803a",
	card: "#343a40",
	offline: "#6c2d2d",
	unavailable: "#1f1f1f",
	blank: "#111111",
};

export function keyImage(view: Pick<KeyView, "image" | "title">): string {
	const fill = backgrounds[view.image] ?? "#243447";
	const { fontSize, lines } = layoutTitle(view.title);
	const lineHeight = Math.round(fontSize * TITLE_LINE_HEIGHT * 10) / 10;
	const firstLineY = 72 - ((lines.length - 1) * lineHeight) / 2 + fontSize * 0.35;
	const label = lines.map((line, index) => {
		const y = Math.round((firstLineY + index * lineHeight) * 10) / 10;
		return `<text x="72" y="${y}" fill="#ffffff" font-family="Arial" font-size="${fontSize}" text-anchor="middle">${escapeXml(line)}</text>`;
	}).join("");
	const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${IMAGE_SIZE}" height="${IMAGE_SIZE}">
		<rect width="${IMAGE_SIZE}" height="${IMAGE_SIZE}" rx="12" fill="${fill}"/>
		${label}
	</svg>`;
	return `data:image/svg+xml;charset=utf-8,${encodeURIComponent(svg)}`;
}

function escapeXml(value: string): string {
	return value
		.replaceAll("&", "&amp;")
		.replaceAll("<", "&lt;")
		.replaceAll(">", "&gt;");
}

