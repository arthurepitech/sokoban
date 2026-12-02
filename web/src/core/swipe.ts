import type { Direction } from "./engine";

/** Shorter moves are taps, or a finger that slipped. */
export const SWIPE_MIN_PX = 24;

/** The direction of a swipe from its start to its end, or null when it is too short. */
export function swipeDirection(dx: number, dy: number, threshold = SWIPE_MIN_PX): Direction | null {
  if (Math.max(Math.abs(dx), Math.abs(dy)) < threshold) return null;
  if (Math.abs(dx) > Math.abs(dy)) return dx > 0 ? "right" : "left";
  return dy > 0 ? "down" : "up";
}
