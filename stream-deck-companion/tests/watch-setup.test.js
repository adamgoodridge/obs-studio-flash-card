import assert from "node:assert/strict";
import test from "node:test";

import { unlinkIfInstalled } from "../scripts/unlink-if-installed.mjs";

test("watch setup skips unlinking when the plugin is absent", () => {
	const calls = [];
	unlinkIfInstalled((args) => {
		calls.push(args);
		return "net.adamgoodrige.obs-flash-card-other\n";
	});
	assert.deepEqual(calls, [["list", "--all"]]);
});

test("watch setup unlinks an installed or linked plugin", () => {
	for (const entry of [
		"net.adamgoodrige.obs-flash-card",
		"net.adamgoodrige.obs-flash-card → /local/plugin",
		"\u001b[32mnet.adamgoodrige.obs-flash-card\u001b[39m",
	]) {
		const calls = [];
		unlinkIfInstalled((args) => {
			calls.push(args);
			return entry;
		});
		assert.deepEqual(calls, [
			["list", "--all"],
			["unlink", "--delete", "net.adamgoodrige.obs-flash-card"],
		]);
	}
});

test("watch setup propagates CLI failures", () => {
	assert.throws(() => unlinkIfInstalled(() => {
		throw new Error("CLI failed");
	}), /CLI failed/);
	assert.throws(() => unlinkIfInstalled((args) => {
		if (args[0] === "list") return "net.adamgoodrige.obs-flash-card";
		throw new Error("unlink failed");
	}), /unlink failed/);
});
