// Reads the levels of bonus/levels (index.tsv and the map files) into src/generated/levels.json,
// which the page imports. The maps are read as they are: the C code of the game checks them.
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";

const root = new URL("../../bonus/levels/", import.meta.url);
const index = readFileSync(new URL("index.tsv", root), "utf8");
const levels = index
  .split("\n")
  .filter((line) => line !== "" && !line.startsWith("#"))
  .map((line) => {
    const [file, name, solution] = line.split("\t");
    if (!file || !name || !solution) throw new Error(`bonus/levels/index.tsv: bad line: ${line}`);
    return { file, name, map: readFileSync(new URL(file, root), "utf8"), solution };
  });
const out = new URL("../src/generated/", import.meta.url);
mkdirSync(out, { recursive: true });
writeFileSync(new URL("levels.json", out), `${JSON.stringify(levels, null, 2)}\n`);
console.log(`src/generated/levels.json: ${levels.length} levels`);
