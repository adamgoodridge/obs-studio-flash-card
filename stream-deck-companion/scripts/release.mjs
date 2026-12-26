import { copyFile, mkdir, rm } from "node:fs/promises";
import { execFileSync } from "node:child_process";
import { resolve } from "node:path";

import { verifyProtocolCompatibility } from "../src/protocol-compatibility.ts";

const plugin = "net.adamgoodrige.obs-flash-card.sdPlugin";
const version = "0.1.0.0";
const dist = resolve("dist");

const npm = process.platform === "win32" ? "npm.cmd" : "npm";
const cli = process.platform === "win32" ? "npx.cmd" : "npx";

console.log("Verifying OBS/companion protocol compatibility...");
const protocol = await verifyProtocolCompatibility();

console.log("Running typecheck and tests...");
execFileSync(npm, ["run", "typecheck"], { stdio: "inherit" });
execFileSync(npm, ["test"], { stdio: "inherit" });

console.log("Building Stream Deck plugin...");
execFileSync(npm, ["run", "build"], { stdio: "inherit" });
execFileSync(cli, [
	"--yes",
	"@elgato/cli",
	"validate",
	plugin,
	"--no-update-check",
], { stdio: "inherit" });

await rm(dist, { recursive: true, force: true });
await mkdir(dist, { recursive: true });
execFileSync(cli, [
	"--yes",
	"@elgato/cli",
	"pack",
	plugin,
	"--output",
	dist,
	"--version",
	version,
	"--force",
	"--no-update-check",
	"--no-file-list",
], { stdio: "inherit" });

const packageFile = resolve(
	dist,
	"net.adamgoodrige.obs-flash-card.streamDeckPlugin",
);
await copyFile(
	packageFile,
	resolve(dist, `obs-flash-card-${version}-macos.streamDeckPlugin`),
);
await copyFile(
	packageFile,
	resolve(dist, `obs-flash-card-${version}-windows.streamDeckPlugin`),
);
await rm(packageFile);

console.log(
	`Release verified for protocol v${protocol.obs}; packages written to ${dist}`,
);
