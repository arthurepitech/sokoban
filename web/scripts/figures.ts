/**
 * The figures the page and the READMEs state, checked against what they are made of, so that
 * none can drift. A figure is marked where it is written: data-figure="NAME" on the HTML
 * element that holds it, <!-- figure:NAME -->VALUE<!-- /figure --> in Markdown.
 *
 * Some figures come from the repository (the levels, the budget of a check, the size of the
 * WebAssembly build...): tests/unit/figures.test.ts checks them on every run. The others come
 * from the suites, and only CI has them all: the C job records its counts and coverage in
 * c-figures.json (make figures), this script runs Vitest and lists Playwright.
 *
 * Usage: node scripts/figures.ts [--write]   (from web/, once src/generated holds c-figures.json
 * and functions.json; --write puts the figures in instead of failing)
 */
import { spawnSync } from "node:child_process";
import { mkdtempSync, readFileSync, readdirSync, rmSync, statSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

export type Facts = Record<string, string>;

const ROOT = fileURLToPath(new URL("../../", import.meta.url));

/** The files that state figures, from the root of the repository. */
export function markedFiles(root: string = ROOT): string[] {
  const adr = readdirSync(join(root, "docs/adr")).filter((name) => name.endsWith(".md"));
  return ["web/index.html", "README.md", "web/README.md", ...adr.map((name) => `docs/adr/${name}`)];
}

const number = (value: number): string => value.toLocaleString("en-US");

function read(root: string, path: string): string {
  return readFileSync(join(root, path), "utf8");
}

/** The one number PATTERN captures in the file at PATH. */
function captured(root: string, path: string, pattern: RegExp): number {
  const found = [...read(root, path).matchAll(new RegExp(pattern, "g"))].map((match) => Number(match[1]));
  if (found.length !== 1 || Number.isNaN(found[0])) throw new Error(`${path}: expected one match of ${pattern}`);
  return found[0] as number;
}

function rows(text: string): string[][] {
  return text
    .split("\n")
    .filter((line) => line !== "" && !line.startsWith("#"))
    .map((line) => line.split("\t"));
}

/** Level 14 in bonus/levels/states.tsv: the columns make states writes, by name. */
function levelFourteen(root: string): Record<string, number> {
  const text = read(root, "bonus/levels/states.tsv");
  const header = text.split("\n").find((line) => line.startsWith("# file\t"))?.slice(2).split("\t") ?? [];
  const row = rows(text).find(([file]) => file === "14.txt");
  if (row === undefined) throw new Error("bonus/levels/states.tsv: no row for 14.txt");
  return Object.fromEntries(row.slice(1).map((value, index) => [header[index + 1] ?? "", Number(value)]));
}

/** The time limit of a check, the same in make -C web states and in the Vitest suite. */
function limitMs(root: string): number {
  const make = captured(root, "web/Makefile", /--limit-ms (\d+)/);
  const vitest = captured(root, "web/tests/integration/engine.test.ts", /expect\(slowest\)\.toBeLessThan\((\d+)\)/);
  if (make !== vitest) throw new Error(`the limit of a check differs: ${make} ms in web/Makefile, ${vitest} ms in the Vitest suite`);
  return make;
}

/** What the repository itself says: no suite has to run. */
export function staticFacts(root: string = ROOT): Facts {
  const fourteen = levelFourteen(root);
  const settled = [...read(root, "bonus/settled.c").matchAll(/\{ 0x[0-9a-f]+ULL, \d+, (\d+),/g)].reduce((sum, match) => sum + Number(match[1]), 0);
  const lines = read(root, "web/platform/curses.c").split("\n").length - 1;
  const unsolvable = fourteen.unsolvable ?? 0;
  const search = fourteen.search ?? 0;
  return {
    levels: String(rows(read(root, "bonus/levels/index.tsv")).length),
    budget: number(captured(root, "bonus/deadlock.h", /#define ANALYSIS_BUDGET \(\(size_t\)(\d+)\)/)),
    "limit-ms": String(limitMs(root)),
    settled: number(settled),
    "random-maps": number(captured(root, "tests/unit/test_push.c", /round < (\d+); round\+\+/)),
    "random-maps-analysis": number(captured(root, "tests/unit/test_deadlock_random.c", /round < (\d+); round\+\+/)),
    "curses-lines": String(Math.round(lines / 10) * 10),
    "wasm-size": `${Math.round(statSync(join(root, "web/src/wasm/sokoban.wasm")).size / 1000)} KB`,
    states: number(fourteen.states ?? 0),
    unsolvable: number(unsolvable),
    fatal: number(fourteen.fatal ?? 0),
    named: number(unsolvable - search - (fourteen.ahead ?? 0)),
    search: number(search),
  };
}

export interface SuiteCounts {
  criterion: number;
  pytest: number;
  vitest: number;
  playwright: number;
  lines: number;
  branches: number;
  functions: number;
}

/** What only the runs of the suites say; each test counted once, not once per device. */
export function suiteFacts(counts: SuiteCounts): Facts {
  return {
    tests: number(counts.criterion + counts.pytest + counts.vitest + counts.playwright),
    criterion: number(counts.criterion),
    pytest: number(counts.pytest),
    vitest: number(counts.vitest),
    playwright: number(counts.playwright),
    "coverage-lines": `${Math.floor(counts.lines)}%`,
    "coverage-branches": `${Math.floor(counts.branches)}%`,
    functions: number(counts.functions),
  };
}

/** One figure written in a file: its name, its text, and where the text is. */
export interface Mark {
  name: string;
  value: string;
  start: number;
  end: number;
}

const MARKS = [/data-figure="([a-z0-9-]+)">([^<]*)</dg, /<!-- figure:([a-z0-9-]+) -->([^<]*)<!-- \/figure -->/dg];

export function marks(text: string): Mark[] {
  return MARKS.flatMap((pattern) =>
    [...text.matchAll(pattern)].map((match) => {
      const [start, end] = match.indices?.[2] ?? [0, 0];
      return { name: match[1] ?? "", value: match[2] ?? "", start, end };
    }),
  );
}

export interface Checked {
  text: string;
  problems: string[];
}

/** TEXT with every figure FACTS knows put right, and the figures that differed; ONLY limits the names. */
export function check(text: string, facts: Facts, only?: ReadonlySet<string>): Checked {
  const problems: string[] = [];
  let result = text;
  for (const mark of marks(text).sort((a, b) => b.start - a.start)) {
    if (only !== undefined && !only.has(mark.name)) continue;
    const wanted = facts[mark.name];
    if (wanted === undefined) problems.push(`unknown figure "${mark.name}"`);
    else if (wanted !== mark.value) {
      problems.push(`${mark.name}: "${mark.value}", should be "${wanted}"`);
      result = result.slice(0, mark.start) + wanted + result.slice(mark.end);
    }
  }
  return { text: result, problems };
}

function run(command: string, args: string[]): string {
  const done = spawnSync(command, args, { encoding: "utf8", maxBuffer: 64 * 1024 * 1024 });
  if (done.status !== 0) throw new Error(`${command} ${args.join(" ")} failed:\n${done.stdout}${done.stderr}`);
  return done.stdout;
}

/** The tests Vitest runs, it.each cases included. */
function vitestCount(): number {
  const folder = mkdtempSync(join(tmpdir(), "figures-"));
  try {
    run("npx", ["vitest", "run", "--reporter=json", `--outputFile=${join(folder, "vitest.json")}`]);
    const report: unknown = JSON.parse(readFileSync(join(folder, "vitest.json"), "utf8"));
    const total = (report as { numTotalTests?: unknown }).numTotalTests;
    if (typeof total !== "number") throw new Error("no numTotalTests in the report of Vitest");
    return total;
  } finally {
    rmSync(folder, { recursive: true, force: true });
  }
}

/** The tests Playwright lists, once each whatever the devices it runs them on. */
export function distinctPlaywrightTests(listing: string): number {
  const tests = listing
    .split("\n")
    .filter((line) => /^\s*\[[^\]]+\] › /.test(line))
    .map((line) => line.replace(/^\s*\[[^\]]+\] › /, ""));
  return new Set(tests).size;
}

function json(path: string): Record<string, unknown> {
  const value: unknown = JSON.parse(readFileSync(path, "utf8"));
  if (typeof value !== "object" || value === null) throw new Error(`${path}: not an object`);
  return value as Record<string, unknown>;
}

function counted(value: unknown, what: string): number {
  if (typeof value !== "number") throw new Error(`no ${what}`);
  return value;
}

function suiteCounts(): SuiteCounts {
  const c = json("src/generated/c-figures.json");
  const functions = json("src/generated/functions.json").functions;
  return {
    criterion: counted(c.criterion, "Criterion count in c-figures.json"),
    pytest: counted(c.pytest, "pytest count in c-figures.json"),
    lines: counted(c.lines, "line coverage in c-figures.json"),
    branches: counted(c.branches, "branch coverage in c-figures.json"),
    functions: Array.isArray(functions) ? functions.length : counted(undefined, "functions in functions.json"),
    vitest: vitestCount(),
    playwright: distinctPlaywrightTests(run("npx", ["playwright", "test", "--list"])),
  };
}

function main(write: boolean): void {
  const facts = { ...staticFacts(), ...suiteFacts(suiteCounts()) };
  let wrong = 0;
  for (const path of markedFiles()) {
    const checked = check(read(ROOT, path), facts);
    for (const problem of checked.problems) console.log(`${path}: ${problem}`);
    wrong += checked.problems.length;
    if (write && checked.problems.length > 0) writeFileSync(join(ROOT, path), checked.text);
  }
  console.log(`${Object.keys(facts).length} figures, ${wrong} to put right${write ? ": written" : ""}`);
  if (wrong > 0 && !write) process.exit(1);
}

if (process.argv[1] !== undefined && import.meta.url === pathToFileURL(process.argv[1]).href) main(process.argv[2] === "--write");
