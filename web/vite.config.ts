import { fileURLToPath } from "node:url";
import { defineConfig } from "vitest/config";
import { thirdParty } from "./scripts/third-party.ts";

const root = fileURLToPath(new URL(".", import.meta.url));

export default defineConfig({
  base: "./",
  // The allowed functions and the levels are read from the root of the repository.
  server: { fs: { allow: [".", "../subject", "../bonus"] } },
  build: {
    target: "es2022",
    assetsInlineLimit: 0,
    rolldownOptions: { input: { index: "index.html", "third-party": "third-party.html" } },
  },
  plugins: [thirdParty(root, fileURLToPath(new URL("../THIRD-PARTY.md", import.meta.url)))],
  test: {
    include: ["tests/unit/**/*.test.ts", "tests/integration/**/*.test.ts"],
    environment: "node",
  },
});
