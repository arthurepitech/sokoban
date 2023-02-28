import { readFileSync, readdirSync } from "node:fs";
import { beforeAll, describe, expect, it } from "vitest";
import { createEngine, type Engine, type ModuleFactory, type Snapshot } from "../../src/core/engine";
import { EXAMPLE_MAP, INVALID_MAP } from "../../src/core/examples";
import { solutionMoves, type Level } from "../../src/core/levels";
import levels from "../../src/generated/levels.json";

const root = new URL("../../../", import.meta.url);
const invalid = new URL("tests/fixtures/maps/invalid/", root);

/** tests/fixtures/errors.tsv: the message the binary prints for each invalid map. */
function expectedErrors(): [string, string][] {
  return readFileSync(new URL("tests/fixtures/errors.tsv", root), "utf8")
    .split("\n")
    .filter((line) => line !== "" && !line.startsWith("#"))
    .map((line) => line.split("\t") as [string, string]);
}

function rows(state: Snapshot): string[] {
  const lines: string[] = [];
  for (let y = 0; y < state.lines; y++)
    lines.push(
      state.cells
        .slice(y * state.cols, (y + 1) * state.cols)
        .map((cell) => cell.char)
        .join(""),
    );
  return lines;
}

let engine: Engine;

/** One box, one push from a corner where it can never move again. */
const corner = "#######\n# X  O#\n#    P#\n#######\n";

beforeAll(async () => {
  const module = (await import("../../src/wasm/sokoban.mjs")) as { default: ModuleFactory };
  engine = await createEngine(module.default, readFileSync(new URL("../../src/wasm/sokoban.wasm", import.meta.url)));
});

describe("the map reader of the binary", () => {
  it("covers every invalid map of the fixtures", () => {
    expect(expectedErrors().map(([name]) => name).sort()).toEqual(readdirSync(invalid).sort());
  });

  it.each(expectedErrors())("refuses %s with the message of the binary", (name, message) => {
    const path = `tests/fixtures/maps/invalid/${name}`;
    const bytes = readFileSync(new URL(name, invalid));
    const text = bytes.toString("utf8");
    expect(new TextEncoder().encode(text)).toEqual(new Uint8Array(bytes));
    const result = engine.check(path, text);
    expect(result).toMatchObject({ ok: false, exitStatus: 84, message: `my_sokoban_bonus: ${path}: ${message}\n` });
    const where = /^line (\d+), column (\d+): /.exec(message);
    expect(result.ok ? null : result.error).toMatchObject({ line: Number(where?.[1] ?? 0), column: Number(where?.[2] ?? 0) });
  });

  it("names the kind of each refusal", () => {
    const kinds = Object.fromEntries(
      expectedErrors().map(([name]) => {
        const result = engine.check(name, readFileSync(new URL(name, invalid), "utf8"));
        return [name, result.ok ? "ok" : result.error.kind];
      }),
    );
    expect(kinds).toMatchObject({
      "not_closed.txt": "not-closed",
      "unreachable_box.txt": "unreachable-box",
      "unreachable_storage.txt": "unreachable-storage",
      "two_players.txt": "several-players",
      "too_few_storage.txt": "too-few-storage",
      "empty.txt": "empty",
      "windows.txt": "bad-character",
    });
  });

  it("draws a messy map as the clean map it holds", () => {
    engine.resize(8, 12);
    expect(engine.load("messy", readFileSync(new URL("tests/fixtures/maps/valid/messy.txt", root), "utf8"))).toEqual({ ok: true });
    expect(rows(engine.snapshot()).map((line) => line.trimEnd())).toEqual(["", "", "  #####", "  #P  ####", "  # X  O #", "  ########", "", ""]);
    expect(engine.snapshot()).toMatchObject({ width: 8, height: 4 });
  });

  it("refuses the loader's invalid example and plays its valid one", () => {
    expect(engine.check("your_map", INVALID_MAP)).toMatchObject({ message: expect.stringContaining("line 2, column 4: 'x' is not allowed") });
    expect(engine.load("your_map", EXAMPLE_MAP)).toEqual({ ok: true });
    expect(engine.snapshot()).toMatchObject({ boxes: 2, status: "playing" });
  });
});

describe("the game of the binary", () => {
  it("draws the map in the middle of the terminal", () => {
    engine.resize(5, 9);
    expect(engine.load("one_push.txt", "#####\n#PXO#\n#####\n")).toEqual({ ok: true });
    expect(rows(engine.snapshot())).toEqual(["         ", "  #####  ", "  #PXO#  ", "  #####  ", "         "]);
    const state = engine.snapshot();
    expect(state.cells[2 * 9 + 3]).toEqual({ char: "P", bold: false, ground: "floor", mark: null });
    expect(state.cells[2 * 9 + 5]).toEqual({ char: "O", bold: false, ground: "storage", mark: null });
    expect(state.cells[0]?.ground).toBe("outside");
  });

  it("wins with exit status 0, then refuses moves as the binary would have exited", () => {
    engine.resize(5, 9);
    engine.load("one_push.txt", "#####\n#PXO#\n#####\n");
    expect(engine.move("right")).toBe("pushed");
    const state = engine.snapshot();
    expect(state).toMatchObject({ status: "solved", exitStatus: 0, moves: 1, pushes: 1, stored: 1 });
    expect(state.cells[2 * 9 + 5]).toEqual({ char: "X", bold: true, ground: "storage", mark: null });
    expect(engine.move("left")).toBe("nothing");
    expect(engine.undo()).toBe(true);
    expect(engine.snapshot()).toMatchObject({ status: "playing", exitStatus: null, moves: 0 });
  });

  it("is lost with exit status 1 when no box can move", () => {
    engine.resize(6, 8);
    engine.load("into_the_corner.txt", corner);
    for (const direction of ["left", "left", "up"] as const) expect(engine.move(direction)).toBe("walked");
    expect(engine.move("left")).toBe("pushed");
    expect(engine.snapshot()).toMatchObject({ status: "stuck", exitStatus: 1 });
    expect(engine.reset()).toBe("reset");
    expect(engine.snapshot()).toMatchObject({ status: "playing", moves: 0, canUndo: false });
  });

  it("asks to enlarge the terminal while the map does not fit, and holds the keys", () => {
    engine.resize(5, 9);
    engine.load("one_push.txt", "#####\n#PXO#\n#####\n");
    engine.resize(2, 30);
    const state = engine.snapshot();
    expect(state.fits).toBe(false);
    expect(rows(state).map((line) => line.trim())).toEqual(["Please enlarge the terminal to", "see the whole map."]);
    expect(engine.move("right")).toBe("nothing");
    engine.resize(3, 5);
    expect(rows(engine.snapshot())).toEqual(["#####", "#PXO#", "#####"]);
  });

  it.each((levels as Level[]).map((level) => [level.name, level] as const))("solves %s with its shipped solution", (_, level) => {
    engine.resize(30, 60);
    expect(engine.load(level.file, level.map)).toEqual({ ok: true });
    const moves = solutionMoves(level.solution);
    moves.forEach((direction, index) => {
      expect(engine.snapshot().status).toBe("playing");
      expect(engine.move(direction)).toBe(level.solution[index] === level.solution[index]?.toUpperCase() ? "pushed" : "walked");
    });
    expect(engine.snapshot()).toMatchObject({ status: "solved", exitStatus: 0, moves: moves.length });
  });
});

/** tests/fixtures/traps.tsv: per level, moves whose last one loses it, and why. */
function traps(): [string, string, string][] {
  return readFileSync(new URL("tests/fixtures/traps.tsv", root), "utf8")
    .split("\n")
    .filter((line) => line !== "" && !line.startsWith("#"))
    .map((line) => line.split("\t") as [string, string, string]);
}

function marked(state: Snapshot, mark: "box" | "square"): [number, number][] {
  return state.cells.flatMap((cell, index) => (cell.mark === mark ? [[Math.floor(index / state.cols), index % state.cols] as [number, number]] : []));
}

/** The slowest key of MOVES, each timed at its best of three games. */
function slowestKey(level: Level, moves: string): number {
  const best: number[] = [];
  for (let run = 0; run < 3; run++) {
    engine.load(level.file, level.map);
    solutionMoves(moves).forEach((direction, index) => {
      const start = performance.now();
      engine.move(direction);
      const time = performance.now() - start;
      best[index] = Math.min(best[index] ?? Infinity, time);
    });
  }
  return Math.max(...best);
}

describe("the bonus analysis of the page", () => {
  const wall = "#######\n#     #\n# X   #\n# P  O#\n#######\n";

  it("ends the game on the push that makes it hopeless, and says why", () => {
    engine.resize(5, 7);
    engine.load("against_wall.txt", wall);
    expect(engine.snapshot()).toMatchObject({ status: "playing", loss: null });
    expect(engine.move("up")).toBe("pushed");
    const state = engine.snapshot();
    expect(state).toMatchObject({ status: "stuck", exitStatus: 1, loss: { kind: "wall", reason: "This box is against a wall with no storage along it: it can never reach one." } });
    expect(marked(state, "box")).toEqual([[1, 2]]);
    expect(marked(state, "square")).toEqual([[1, 1], [1, 3], [1, 4], [1, 5]]);
    expect(engine.move("right")).toBe("nothing");
  });

  it("plays on after undo, and after a restart", () => {
    engine.resize(5, 7);
    engine.load("against_wall.txt", wall);
    engine.move("up");
    expect(engine.undo()).toBe(true);
    expect(engine.snapshot()).toMatchObject({ status: "playing", exitStatus: null, loss: null });
    expect(marked(engine.snapshot(), "box")).toEqual([]);
    engine.move("up");
    expect(engine.reset()).toBe("reset");
    expect(engine.snapshot()).toMatchObject({ status: "playing", loss: null, moves: 0 });
  });

  it("names the subject's loss as well", () => {
    engine.resize(6, 8);
    engine.load("into_the_corner.txt", corner);
    for (const direction of ["left", "left", "up", "left"] as const) engine.move(direction);
    expect(engine.snapshot()).toMatchObject({ status: "stuck", loss: { kind: "stuck", reason: "No box can move any more." } });
  });

  it("ends a map lost from the start before the first key", () => {
    engine.resize(6, 8);
    engine.load("corner.txt", "######\n#P X #\n#   O#\n######\n");
    expect(engine.snapshot()).toMatchObject({ status: "stuck", exitStatus: 1, loss: { kind: "wall" } });
    expect(engine.move("right")).toBe("nothing");
  });

  it.each(traps())("loses %s on the last move of %s (%s)", (file, moves, kind) => {
    const level = (levels as Level[]).find((entry) => entry.file === file);
    if (level === undefined) throw new Error(`no level ${file}`);
    engine.resize(30, 60);
    engine.load(level.file, level.map);
    const directions = solutionMoves(moves);
    directions.forEach((direction, index) => {
      expect(engine.snapshot().loss, `before move ${index + 1}`).toBeNull();
      engine.move(direction);
    });
    expect(engine.snapshot()).toMatchObject({ status: "stuck", exitStatus: 1, loss: { kind } });
    expect(marked(engine.snapshot(), "box").length).toBeGreaterThan(0);
  });

  it("judges every move of every solution and trap in under 20 ms", () => {
    engine.resize(30, 60);
    const all = levels as Level[];
    const slowest = Math.max(
      ...all.map((level) => slowestKey(level, level.solution)),
      ...traps().map(([file, moves]) => slowestKey(all.find((level) => level.file === file) ?? (all[0] as Level), moves)),
    );
    expect(slowest).toBeLessThan(20);
  });
});
