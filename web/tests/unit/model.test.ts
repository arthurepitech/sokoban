import { readFileSync } from "node:fs";
import { describe, expect, it } from "vitest";
import { LOSSES, MAP_STATUSES, MARKS, TILES, lossOf, mapErrorOf, markOf, tileOf } from "../../src/core/model";

const read = (path: string): string => readFileSync(new URL(`../../../${path}`, import.meta.url), "utf8");
const mapHeader = read("include/map.h");
const deadlockHeader = read("bonus/deadlock.h");

/** The members of a C enum of HEADER, in order, as the TypeScript names them. */
function members(header: string, prefix: string, type: string): string[] {
  const body = new RegExp(`typedef enum \\w+ \\{([^}]*)\\} ${type};`).exec(header)?.[1];
  if (body === undefined) throw new Error(`no enum ${type}`);
  return body
    .split(",")
    .map((member) => member.trim())
    .filter((member) => member !== "")
    .map((member) => member.slice(prefix.length).toLowerCase().replace(/_/g, "-"));
}

function define(header: string, name: string): number {
  const value = new RegExp(`#define ${name} (\\d+)`).exec(header)?.[1];
  if (value === undefined) throw new Error(`no ${name}`);
  return Number(value);
}

describe("the map model mirrors include/map.h", () => {
  it("names the tiles in the order of tile_t", () => {
    expect([...TILES]).toEqual(members(mapHeader, "TILE_", "tile_t"));
  });

  it("names the statuses in the order of map_status_t", () => {
    expect([...MAP_STATUSES]).toEqual(members(mapHeader, "MAP_", "map_status_t"));
  });

  it("reads the numbers the C code returns", () => {
    expect(tileOf(3)).toBe("wall");
    expect(tileOf(99)).toBe("outside");
    expect(mapErrorOf(6, 2, 8)).toEqual({ kind: "not-closed", line: 2, column: 8 });
    expect(() => mapErrorOf(0, 0, 0)).toThrow("not a map error");
    expect(() => mapErrorOf(42, 0, 0)).toThrow("not a map error");
  });
});

describe("the losses mirror bonus/deadlock.h", () => {
  it("names them in the order of loss_t", () => {
    expect([...LOSSES]).toEqual(members(deadlockHeader, "LOSS_", "loss_t"));
  });

  it("uses the bits of MARK_BOX and MARK_SQUARE", () => {
    expect(MARKS).toEqual({ box: define(deadlockHeader, "MARK_BOX"), square: define(deadlockHeader, "MARK_SQUARE") });
  });

  it("reads the numbers the C code returns", () => {
    expect(lossOf(0)).toBeNull();
    expect(lossOf(3)).toBe("wall");
    expect(lossOf(99)).toBeNull();
    expect(markOf(0)).toBeNull();
    expect(markOf(MARKS.box)).toBe("box");
    expect(markOf(MARKS.square)).toBe("square");
    expect(markOf(MARKS.box | MARKS.square)).toBe("box");
  });
});
