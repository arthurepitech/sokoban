/**
 * Reads functions.json, written by ci/check_subject.py on the compiled binary, and decides
 * what the page may claim. Only a passing recording of the very commit the site is built
 * from counts as verified: anything else is said plainly, never shown as a success.
 */

export interface ImportedSymbol {
  name: string;
  library: string;
  authorized: boolean;
}

/** What one binary imports: my_sokoban, or the bonus build the page runs. */
export interface Imports {
  binary: string;
  libraries: { name: string; authorized: boolean }[];
  functions: ImportedSymbol[];
}

export interface Recording {
  commit: string;
  runner: string;
  image: string;
  compiler: string;
  binary: string;
  libraries: { name: string; authorized: boolean }[];
  functions: ImportedSymbol[];
  variables: ImportedSymbol[];
  startup: string[];
  makefile: { rule: string; works: boolean }[];
  /** my_sokoban_bonus, checked the same way; null in a recording made before it existed. */
  bonus: Imports | null;
  passed: boolean;
}

export type SubjectCheck =
  | { state: "missing" }
  | { state: "verified" | "failed" | "unknown-build"; recording: Recording }
  | { state: "other-commit"; recording: Recording; buildCommit: string };

type Json = Record<string, unknown>;

const isObject = (value: unknown): value is Json => typeof value === "object" && value !== null && !Array.isArray(value);
const isString = (value: unknown): value is string => typeof value === "string";

function readSymbols(value: unknown): ImportedSymbol[] | null {
  if (!Array.isArray(value)) return null;
  const symbols = value.flatMap((entry: unknown) =>
    isObject(entry) && isString(entry.name) && isString(entry.library) && typeof entry.authorized === "boolean"
      ? [{ name: entry.name, library: entry.library, authorized: entry.authorized }]
      : [],
  );
  return symbols.length === value.length ? symbols : null;
}

function readLibraries(value: unknown): Recording["libraries"] | null {
  if (!Array.isArray(value)) return null;
  const libraries = value.flatMap((entry: unknown) =>
    isObject(entry) && isString(entry.name) && typeof entry.authorized === "boolean" ? [{ name: entry.name, authorized: entry.authorized }] : [],
  );
  return libraries.length === value.length ? libraries : null;
}

function readImports(value: unknown): Imports | null {
  if (!isObject(value) || !isString(value.binary)) return null;
  const functions = readSymbols(value.functions);
  const libraries = readLibraries(value.libraries);
  if (functions === null || functions.length === 0 || libraries === null) return null;
  return { binary: value.binary, libraries, functions: [...functions].sort((a, b) => a.name.localeCompare(b.name)) };
}

const isClean = (imports: Imports): boolean => imports.functions.every((entry) => entry.authorized) && imports.libraries.every((library) => library.authorized);

/** Validates the JSON from CI. Anything malformed reads as no recording at all. */
export function parseRecording(raw: unknown): Recording | null {
  if (!isObject(raw) || !isString(raw.commit) || !isString(raw.runner) || !isString(raw.compiler) || !isString(raw.binary)) return null;
  if (!isObject(raw.makefile) || typeof raw.passed !== "boolean" || !Array.isArray(raw.startup) || !raw.startup.every(isString)) return null;
  const functions = readSymbols(raw.functions);
  const variables = readSymbols(raw.variables);
  const libraries = readLibraries(raw.libraries);
  if (functions === null || functions.length === 0 || variables === null || libraries === null) return null;
  const bonus = raw.bonus === undefined ? null : readImports(raw.bonus);
  if (raw.bonus !== undefined && bonus === null) return null;
  return {
    commit: raw.commit,
    runner: raw.runner,
    image: isString(raw.image) ? raw.image : "",
    compiler: raw.compiler,
    binary: raw.binary,
    libraries,
    functions: [...functions].sort((a, b) => a.name.localeCompare(b.name)),
    variables: [...variables].sort((a, b) => a.name.localeCompare(b.name)),
    startup: [...raw.startup].sort(),
    makefile: Object.entries(raw.makefile).map(([rule, works]) => ({ rule, works: works === true })),
    bonus,
    passed: raw.passed,
  };
}

/** Trusts neither the passed flag alone nor a recording of another commit. */
export function subjectCheck(raw: unknown, buildCommit: string | undefined): SubjectCheck {
  const recording = parseRecording(raw);
  if (recording === null) return { state: "missing" };
  const clean =
    recording.passed &&
    isClean(recording) &&
    (recording.bonus === null || isClean(recording.bonus)) &&
    recording.makefile.every((rule) => rule.works);
  if (!clean) return { state: "failed", recording };
  if (buildCommit === undefined || buildCommit === "") return { state: "unknown-build", recording };
  if (buildCommit !== recording.commit) return { state: "other-commit", recording, buildCommit };
  return { state: "verified", recording };
}

export function shortSha(commit: string): string {
  return commit.slice(0, 7);
}

/** "22 functions imported, all authorized by the subject", or how many are not. */
export function summary(recording: Imports): string {
  const total = recording.functions.length;
  const refused = recording.functions.filter((entry) => !entry.authorized).length;
  const imported = `${total} function${total === 1 ? "" : "s"} imported`;
  if (refused === 0) return `${imported}, all authorized by the subject`;
  return `${imported}, ${refused} not authorized by the subject`;
}

export interface AllowedList {
  libraries: string[];
  functions: string[];
}

/** subject/allowed-functions.txt: "library NAME" lines, then function names; # comments. */
export function parseAllowed(text: string): AllowedList {
  const allowed: AllowedList = { libraries: [], functions: [] };
  for (const line of text.split("\n")) {
    const words = line.trim().split(/\s+/);
    const [first, second] = words;
    if (first === undefined || first === "" || first.startsWith("#")) continue;
    if (first === "library" && second !== undefined) allowed.libraries.push(second);
    else allowed.functions.push(first);
  }
  return allowed;
}
