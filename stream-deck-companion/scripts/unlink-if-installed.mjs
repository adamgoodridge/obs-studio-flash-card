import { execFileSync } from "node:child_process";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { stripVTControlCharacters } from "node:util";

const uuid = "net.adamgoodrige.obs-flash-card";

export function unlinkIfInstalled(runCli) {
	const plugins = stripVTControlCharacters(runCli(["list", "--all"]));
	const installed = plugins.split(/\r?\n/).some((line) =>
		line.trim().split(/\s+/)[0] === uuid,
	);
	if (installed) {
		runCli(["unlink", "--delete", uuid]);
	}
}

if (fileURLToPath(import.meta.url) === resolve(process.argv[1] ?? "")) {
	const windows = process.platform === "win32";
	unlinkIfInstalled((args) => execFileSync(
		windows ? "npx.cmd" : "npx",
		["--yes", "@elgato/cli", ...args],
		{
			encoding: "utf8",
			shell: windows,
			stdio: args[0] === "list" ? ["ignore", "pipe", "inherit"] : "inherit",
		},
	));
}
