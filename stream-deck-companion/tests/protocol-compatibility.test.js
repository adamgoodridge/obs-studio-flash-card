import assert from "node:assert/strict";
import { mkdtemp, writeFile } from "node:fs/promises";
import { tmpdir } from "node:os";
import { join } from "node:path";
import test from "node:test";

import { verifyProtocolCompatibility } from "../src/protocol-compatibility.ts";

test("release accepts matching OBS and companion protocol versions", async () => {
	const folder = await mkdtemp(join(tmpdir(), "flash-card-protocol-"));
	const protocolHeader = join(folder, "controller-protocol.hpp");
	const clientModel = join(folder, "model.ts");
	await writeFile(protocolHeader,
		"inline constexpr int Version = 7;\n");
	await writeFile(clientModel, "export const PROTOCOL_VERSION = 7;\n");
	assert.deepEqual(await verifyProtocolCompatibility({
		protocolHeader,
		clientModel,
	}), { obs: 7, companion: 7 });
});

test("release rejects incompatible OBS and companion protocols", async () => {
	const folder = await mkdtemp(join(tmpdir(), "flash-card-protocol-"));
	const protocolHeader = join(folder, "controller-protocol.hpp");
	const clientModel = join(folder, "model.ts");
	await writeFile(protocolHeader,
		"inline constexpr int Version = 7;\n");
	await writeFile(clientModel, "export const PROTOCOL_VERSION = 8;\n");
	await assert.rejects(
		verifyProtocolCompatibility({ protocolHeader, clientModel }),
		/Protocol mismatch: OBS v7, companion v8/,
	);
});
