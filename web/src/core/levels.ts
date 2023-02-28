import type { Direction } from "./engine";

/** A level of bonus/levels, as scripts/build-levels.mjs writes it. */
export interface Level {
  file: string;
  name: string;
  map: string;
  /** The fewest moves, proven by the solver of the tests: u d l r walk, U D L R push. */
  solution: string;
}

const DIRECTIONS: Record<string, Direction> = { u: "up", d: "down", l: "left", r: "right" };

export function solutionMoves(solution: string): Direction[] {
  return [...solution].map((letter) => {
    const direction = DIRECTIONS[letter.toLowerCase()];
    if (direction === undefined) throw new Error(`not a move: ${letter}`);
    return direction;
  });
}

export function isLevel(value: unknown): value is Level {
  if (typeof value !== "object" || value === null) return false;
  const level = value as Record<string, unknown>;
  return ["file", "name", "map", "solution"].every((key) => typeof level[key] === "string");
}
