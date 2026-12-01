/**
 * The page as a terminal: a board of WIDTH x HEIGHT pixels holds LINES x COLS square cells
 * of the zoom's size. The C code decides, from those two numbers, whether the map fits.
 */

/** Cell sizes in pixels, from the smallest to the largest zoom. */
export const ZOOMS = [12, 14, 16, 20, 24, 28, 32, 36, 40, 48, 56, 64, 72] as const;

/** The zoom a level opens with, when the board has room for it. */
export const DEFAULT_ZOOM = ZOOMS.indexOf(48);

interface GridSize {
  lines: number;
  cols: number;
}

export function gridSize(width: number, height: number, zoom: number): GridSize {
  const cell = ZOOMS[clampZoom(zoom)] ?? ZOOMS[0];
  return { lines: Math.max(0, Math.floor(height / cell)), cols: Math.max(0, Math.floor(width / cell)) };
}

export function clampZoom(zoom: number): number {
  return Math.min(ZOOMS.length - 1, Math.max(0, Math.round(zoom)));
}

/**
 * The largest zoom, up to DEFAULT_ZOOM, at which a map of MAP_WIDTH x MAP_HEIGHT fits the
 * board; the smallest zoom when none does (the game then asks to enlarge the terminal).
 */
export function fittingZoom(width: number, height: number, mapWidth: number, mapHeight: number): number {
  for (let zoom = DEFAULT_ZOOM; zoom > 0; zoom--) {
    const grid = gridSize(width, height, zoom);
    if (grid.cols >= mapWidth && grid.lines >= mapHeight) return zoom;
  }
  return 0;
}
