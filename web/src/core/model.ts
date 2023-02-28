/**
 * The map model of include/map.h and the losses of bonus/deadlock.h, mirrored: the same
 * names in the same order, so that a number the C code returns means the same thing here.
 * tests/unit/model.test.ts reads the headers and fails when the two differ.
 */

/** tile_t: the static layer. Outside is never reached by the player, and never drawn. */
export const TILES = ["outside", "floor", "storage", "wall"] as const;
export type Tile = (typeof TILES)[number];

/** map_status_t, in the order of the checks: the first that fails is reported. */
export const MAP_STATUSES = [
  "ok",
  "empty",
  "bad-character",
  "no-player",
  "several-players",
  "too-large",
  "not-closed",
  "unreachable-box",
  "unreachable-storage",
  "no-box",
  "too-few-storage",
  "no-memory",
] as const;
type MapStatus = (typeof MAP_STATUSES)[number];
type MapErrorKind = Exclude<MapStatus, "ok">;

/** Where a map was refused: line and column count from 1, and are 0 when nowhere in particular. */
export interface MapError {
  kind: MapErrorKind;
  line: number;
  column: number;
}

export function tileOf(index: number): Tile {
  return TILES[index] ?? "outside";
}

export function mapErrorOf(index: number, line: number, column: number): MapError {
  const status = MAP_STATUSES[index];
  if (status === undefined || status === "ok") throw new Error(`not a map error: ${index}`);
  return { kind: status, line, column };
}

/** loss_t: why the analysis proved a position lost, from the subject's rule to the exhaustive search. */
export const LOSSES = ["none", "stuck", "corner", "wall", "dead-square", "frozen", "diagonal", "matching", "corral", "search"] as const;
export type LossKind = Exclude<(typeof LOSSES)[number], "none">;

/** MARK_BOX and MARK_SQUARE: what a loss points at on the board. */
export const MARKS = { box: 1, square: 2 } as const;
export type Mark = "box" | "square" | null;

export function lossOf(index: number): LossKind | null {
  const loss = LOSSES[index];
  return loss === undefined || loss === "none" ? null : loss;
}

export function markOf(bits: number): Mark {
  if ((bits & MARKS.box) !== 0) return "box";
  return (bits & MARKS.square) !== 0 ? "square" : null;
}
