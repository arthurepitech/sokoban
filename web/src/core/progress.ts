/**
 * Solved levels and the best number of moves for each, kept in this browser only. Storage
 * may be missing, full or refused (private browsing): the game then works without it.
 */

const KEY = "my_sokoban.progress.v1";

export type Progress = Record<string, { best: number }>;

export interface ProgressStore {
  getItem(key: string): string | null;
  setItem(key: string, value: string): void;
}

function isProgress(value: unknown): value is Progress {
  if (typeof value !== "object" || value === null || Array.isArray(value)) return false;
  return Object.values(value).every(
    (entry: unknown) =>
      typeof entry === "object" && entry !== null && Number.isInteger((entry as { best?: unknown }).best) && (entry as { best: number }).best > 0,
  );
}

export function readProgress(store: ProgressStore | null): Progress {
  try {
    const parsed: unknown = JSON.parse(store?.getItem(KEY) ?? "{}");
    return isProgress(parsed) ? parsed : {};
  } catch {
    return {};
  }
}

/** Records a solve; returns the progress to show and whether it is a new best. */
export function recordSolve(progress: Progress, level: string, moves: number): { progress: Progress; best: boolean } {
  const previous = progress[level]?.best;
  if (previous !== undefined && previous <= moves) return { progress, best: false };
  return { progress: { ...progress, [level]: { best: moves } }, best: true };
}

/** False when the browser refused to keep it; the page says so instead of failing. */
export function saveProgress(store: ProgressStore | null, progress: Progress): boolean {
  try {
    if (store === null) return false;
    store.setItem(KEY, JSON.stringify(progress));
    return true;
  } catch {
    return false;
  }
}

/** localStorage, or null where reading it throws (blocked storage). */
export function browserStore(): ProgressStore | null {
  try {
    return window.localStorage;
  } catch {
    return null;
  }
}
