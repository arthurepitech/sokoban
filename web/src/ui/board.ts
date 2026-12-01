import type { Cell, Snapshot } from "../core/engine";
import { h } from "./dom";

/**
 * How a cell of the C screen looks. The characters stay those of the subject (# X O P); the
 * class only styles them. While the map does not fit, the screen holds the C message, so a P
 * there is a letter, not the player. A lost game marks the boxes and squares of its reason.
 */
function cellClass(cell: Cell, fits: boolean): string {
  const base = baseClass(cell, fits);
  if (!fits || cell.mark === null) return base;
  return `${base} t-mark t-mark--${cell.mark}`.trimStart();
}

function baseClass(cell: Cell, fits: boolean): string {
  if (!fits) return cell.char === " " ? "" : "t-text";
  switch (cell.char) {
    case "#":
      return "t-wall";
    case "X":
      return cell.bold ? "t-box t-box--stored" : "t-box";
    case "O":
      return "t-goal";
    case "P":
      return cell.bold ? "t-player t-player--stored" : "t-player";
    case " ":
      return cell.ground === "floor" || cell.ground === "storage" ? "t-floor" : "";
    default:
      return "t-text";
  }
}

/** The terminal of the page: LINES x COLS square cells, redrawn where they changed. */
export class BoardView {
  readonly element: HTMLElement;
  private cells: HTMLSpanElement[] = [];
  private lines = -1;
  private cols = -1;

  constructor() {
    this.element = h("div", { class: "board", "aria-hidden": "true" });
  }

  private rebuild(lines: number, cols: number): void {
    this.cells = Array.from({ length: lines * cols }, () => h("span", {}));
    this.element.replaceChildren(...this.cells);
    this.element.style.setProperty("--lines", String(lines));
    this.element.style.setProperty("--cols", String(cols));
    this.lines = lines;
    this.cols = cols;
  }

  render(snapshot: Snapshot, cellSize: number): void {
    if (snapshot.lines !== this.lines || snapshot.cols !== this.cols) this.rebuild(snapshot.lines, snapshot.cols);
    this.element.style.setProperty("--cell", `${cellSize}px`);
    this.element.classList.toggle("board--message", !snapshot.fits);
    snapshot.cells.forEach((cell, index) => {
      const span = this.cells[index];
      if (span === undefined) return;
      const name = cellClass(cell, snapshot.fits);
      const text = cell.char === " " ? "" : cell.char;
      if (span.className !== name) {
        const arrived = name === "t-box t-box--stored" && span.className !== "";
        span.className = name;
        if (arrived) span.classList.add("t-arrived");
      }
      if (span.textContent !== text) span.textContent = text;
    });
  }
}
