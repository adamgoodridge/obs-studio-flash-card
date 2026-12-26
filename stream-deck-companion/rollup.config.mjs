import commonjs from "@rollup/plugin-commonjs";
import { nodeResolve } from "@rollup/plugin-node-resolve";
import typescript from "@rollup/plugin-typescript";

export default {
	input: "src/plugin.ts",
	output: {
		file: "net.adamgoodrige.obs-flash-card.sdPlugin/bin/plugin.js",
		format: "esm",
		sourcemap: true,
	},
	plugins: [
		typescript(),
		nodeResolve({ preferBuiltins: true }),
		commonjs(),
	],
};
