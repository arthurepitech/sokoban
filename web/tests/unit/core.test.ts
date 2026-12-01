import { describe, expect, it } from "vitest";
import { announce } from "../../src/core/announce";
import type { Snapshot } from "../../src/core/engine";
import { DEFAULT_ZOOM, ZOOMS, clampZoom, fittingZoom, gridSize } from "../../src/core/layout";
import { isLevel, solutionMoves } from "../../src/core/levels";
import { readProgress, recordSolve, saveProgress, type ProgressStore } from "../../src/core/progress";
import { SWIPE_MIN_PX, swipeDirection } from "../../src/core/swipe";

function state(changes: Partial<Snapshot> = {}): Snapshot {
  return { lines: 10, cols: 10, fits: true, cells: [], moves: 3, pushes: 1, boxes: 2, stored: 1, width: 5, height: 3, status: "playing", exitStatus: null, canUndo: true, loss: null, nodes: 0, ...changes };
}

class MemoryStore implements ProgressStore {
  readonly items = new Map<string, string>();
  getItem(key: string): string | null {
    return this.items.get(key) ?? null;
  }
  setItem(key: string, value: string): void {
    this.items.set(key, value);
  }
}

describe("swipeDirection", () => {
  it("reads the larger axis", () => {
    expect(swipeDirection(40, 10)).toBe("right");
    expect(swipeDirection(-40, 10)).toBe("left");
    expect(swipeDirection(5, 30)).toBe("down");
    expect(swipeDirection(5, -30)).toBe("up");
  });

  it("ignores taps and slips", () => {
    expect(swipeDirection(SWIPE_MIN_PX - 1, 0)).toBeNull();
    expect(swipeDirection(0, 0)).toBeNull();
    expect(swipeDirection(SWIPE_MIN_PX, 0)).toBe("right");
  });
});

describe("layout", () => {
  it("counts the whole cells a board holds", () => {
    const cell = ZOOMS[DEFAULT_ZOOM] ?? 0;
    expect(gridSize(cell * 10 + cell - 1, cell * 4, DEFAULT_ZOOM)).toEqual({ lines: 4, cols: 10 });
    expect(gridSize(0, 0, DEFAULT_ZOOM)).toEqual({ lines: 0, cols: 0 });
  });

  it("keeps the zoom in range", () => {
    expect(clampZoom(-3)).toBe(0);
    expect(clampZoom(99)).toBe(ZOOMS.length - 1);
    expect(clampZoom(2.4)).toBe(2);
  });

  it("opens with the largest zoom that shows the whole map, up to the default", () => {
    expect(fittingZoom(2000, 2000, 5, 3)).toBe(DEFAULT_ZOOM);
    const zoom = fittingZoom(300, 300, 12, 7);
    const cell = ZOOMS[zoom] ?? 0;
    expect(Math.floor(300 / cell)).toBeGreaterThanOrEqual(12);
    expect(Math.floor(300 / (ZOOMS[zoom + 1] ?? Infinity))).toBeLessThan(12);
    expect(fittingZoom(50, 50, 40, 40)).toBe(0);
  });
});

describe("progress", () => {
  it("keeps the best number of moves per level", () => {
    let progress = readProgress(new MemoryStore());
    expect(progress).toEqual({});
    ({ progress } = recordSolve(progress, "01.txt", 9));
    expect(recordSolve(progress, "01.txt", 12)).toEqual({ progress, best: false });
    const better = recordSolve(progress, "01.txt", 5);
    expect(better.best).toBe(true);
    expect(better.progress["01.txt"]).toEqual({ best: 5 });
  });

  it("survives a reload, and refuses what it did not write", () => {
    const store = new MemoryStore();
    expect(saveProgress(store, { "01.txt": { best: 5 } })).toBe(true);
    expect(readProgress(store)).toEqual({ "01.txt": { best: 5 } });
    for (const bad of ["not json", "[]", '{"01.txt": {"best": -1}}', '{"01.txt": {"best": "5"}}', '{"01.txt": 3}', "null"]) {
      store.setItem("my_sokoban.progress.v1", bad);
      expect(readProgress(store)).toEqual({});
    }
  });

  it("works without storage", () => {
    const refusing: ProgressStore = {
      getItem: () => {
        throw new Error("blocked");
      },
      setItem: () => {
        throw new Error("full");
      },
    };
    expect(readProgress(refusing)).toEqual({});
    expect(saveProgress(refusing, {})).toBe(false);
    expect(readProgress(null)).toEqual({});
    expect(saveProgress(null, {})).toBe(false);
  });
});

describe("levels", () => {
  it("reads a solution as moves", () => {
    expect(solutionMoves("rRurD")).toEqual(["right", "right", "up", "right", "down"]);
    expect(() => solutionMoves("rx")).toThrow("not a move: x");
  });

  it("recognises a level", () => {
    expect(isLevel({ file: "01.txt", name: "First", map: "#", solution: "r" })).toBe(true);
    expect(isLevel({ file: "01.txt", name: "First", map: "#" })).toBe(false);
    expect(isLevel(null)).toBe(false);
  });
});

describe("announce", () => {
  it("says the move and the boxes on storage", () => {
    expect(announce("walked", "up", state())).toBe("Moved up.");
    expect(announce("pushed", "left", state())).toBe("Pushed a box left. 1 of 2 boxes on storage.");
    expect(announce("blocked", "down", state())).toBe("Blocked down.");
    expect(announce("reset", null, state({ stored: 0, boxes: 1 }))).toBe("Reset. 0 of 1 box on storage.");
    expect(announce("redrawn", null, state())).toBe("");
  });

  it("says how the game ended, with the exit status of the binary", () => {
    expect(announce("pushed", "right", state({ status: "solved", stored: 2, moves: 1 }))).toBe(
      "Pushed a box right. 2 of 2 boxes on storage. Solved in 1 move: my_sokoban_bonus exits with status 0.",
    );
    expect(announce("pushed", "right", state({ status: "stuck" }))).toBe(
      "Pushed a box right. 1 of 2 boxes on storage. No box can move any more: my_sokoban_bonus exits with status 1.",
    );
  });

  it("says why a game the analysis proved lost is lost", () => {
    const loss = { kind: "corner", reason: "This box is in a corner." } as const;
    expect(announce("pushed", "up", state({ status: "stuck", loss }))).toBe(
      "Pushed a box up. 1 of 2 boxes on storage. Lost: This box is in a corner. my_sokoban_bonus exits with status 1.",
    );
  });

  it("asks to zoom out when a key is held because the map is hidden", () => {
    expect(announce("nothing", "up", state({ fits: false }))).toBe("The board is too small for the map: zoom out.");
    expect(announce("nothing", "up", state())).toBe("");
  });
});
