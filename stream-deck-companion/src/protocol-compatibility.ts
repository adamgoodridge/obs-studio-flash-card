import { readFile } from "node:fs/promises";
import { resolve } from "node:path";

export async function verifyProtocolCompatibility({
	protocolHeader = resolve(
		"..",
		"src",
		"domain",
		"controller-protocol.hpp",
	),
	clientModel = resolve("src", "model.ts"),
}: {
	protocolHeader?: string;
	clientModel?: string;
} = {}): Promise<{ obs: number; companion: number }> {
	const [header, model] = await Promise.all([
		readFile(protocolHeader, "utf8"),
		readFile(clientModel, "utf8"),
	]);
	const obsMatch = header.match(
		/inline\s+constexpr\s+int\s+Version\s*=\s*(\d+)/,
	);
	const companionMatch = model.match(
		/PROTOCOL_VERSION\s*=\s*(\d+)/,
	);
	if (!obsMatch || !companionMatch)
		throw new Error("Unable to determine OBS and companion protocol versions");
	const obs = Number(obsMatch[1]);
	const companion = Number(companionMatch[1]);
	if (obs !== companion) {
		throw new Error(
			`Protocol mismatch: OBS v${obs}, companion v${companion}`,
		);
	}
	return { obs, companion };
}
