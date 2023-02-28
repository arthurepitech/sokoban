import { announce } from "../core/announce";
import type { Direction, Engine, PlayEvent, Snapshot } from "../core/engine";
import { DEFAULT_ZOOM, ZOOMS, clampZoom, fittingZoom, gridSize } from "../core/layout";
import { swipeDirection } from "../core/swipe";
import { BoardView } from "./board";
import { h } from "./dom";
import { icon } from "./icons";

/** What is being played: a level of the list, or a map pasted by the visitor. */
export interface Game {
  title: string;
  file: string;
  map: string;
  fewest: number | null;
  best: number | null;
}

interface GameEvents {
  /** The game was solved in MOVES; returns the best number of moves kept for it. */
  solved(game: Game, moves: number): number | null;
  next(): void;
}

const ARROWS: Record<string, Direction> = { ArrowUp: "up", ArrowDown: "down", ArrowLeft: "left", ArrowRight: "right" };

function stat(label: string): { element: HTMLElement; value: HTMLElement } {
  const value = h("dd", {}, "0");
  return { element: h("div", { class: "stat" }, h("dt", {}, label), value), value };
}

function button(label: string, name: string, className = "button"): HTMLButtonElement {
  return h("button", { type: "button", class: className, "aria-label": label, title: label }, icon(name));
}

/** The terminal, its counters and its controls, around one Engine. */
export class GameView {
  readonly element: HTMLElement;
  private readonly board = new BoardView();
  private readonly viewport: HTMLElement;
  private readonly command = h("code", { class: "terminal__command" });
  private readonly size = h("span", { class: "terminal__size" });
  private readonly status = h("p", { class: "game__status", role: "status", "aria-live": "polite" });
  private readonly result = h("div", { class: "result", hidden: "" });
  private readonly stats = { moves: stat("Moves"), pushes: stat("Pushes"), stored: stat("On storage"), best: stat("Your best"), fewest: stat("Fewest") };
  private readonly undoButton = button("Undo the last move (U)", "undo", "control");
  private readonly zoomOut = button("Zoom out (-)", "minus", "control");
  private readonly zoomIn = button("Zoom in (+)", "plus", "control");
  private game: Game | null = null;
  private zoom = DEFAULT_ZOOM;
  private lastStatus: Snapshot["status"] = "playing";
  private shownResult = "";
  private touchStart: { x: number; y: number } | null = null;

  constructor(
    private readonly engine: Engine,
    private readonly events: GameEvents,
  ) {
    this.viewport = h(
      "div",
      { class: "terminal__screen", tabindex: "0", role: "application", "aria-roledescription": "game board", "aria-label": "Game board", "aria-describedby": "game-keys" },
      this.board.element,
    );
    const reset = button("Reset the level (space)", "reset", "control");
    reset.addEventListener("click", () => this.play(() => this.engine.reset(), null));
    this.undoButton.addEventListener("click", () => this.undo());
    this.zoomOut.addEventListener("click", () => this.setZoom(this.zoom - 1));
    this.zoomIn.addEventListener("click", () => this.setZoom(this.zoom + 1));
    this.element = h(
      "div",
      { class: "game" },
      h(
        "div",
        { class: "terminal" },
        h("div", { class: "terminal__bar" }, h("span", { class: "terminal__dots", "aria-hidden": "true" }), this.command, this.size),
        this.viewport,
      ),
      this.status,
      this.result,
      h("dl", { class: "stats" }, ...Object.values(this.stats).map((entry) => entry.element)),
      h("div", { class: "controls", role: "group", "aria-label": "Game controls" }, this.undoButton, reset, this.zoomOut, this.zoomIn),
      this.pad(),
      h("p", { class: "game__keys", id: "game-keys" }, "Arrow keys or swipes move; space resets; U undoes; + and - zoom."),
    );
    this.listen();
  }

  private pad(): HTMLElement {
    const pad = h("div", { class: "pad", role: "group", "aria-label": "Move" });
    for (const direction of ["up", "left", "down", "right"] as const) {
      const key = button(`Move ${direction}`, `arrow-${direction}`, `pad__key pad__key--${direction}`);
      key.addEventListener("click", () => this.move(direction));
      pad.append(key);
    }
    return pad;
  }

  private listen(): void {
    this.element.addEventListener("keydown", (event) => this.onKey(event));
    this.viewport.addEventListener("pointerdown", (event) => {
      this.touchStart = { x: event.clientX, y: event.clientY };
    });
    this.viewport.addEventListener("pointerup", (event) => {
      if (this.touchStart === null) return;
      const direction = swipeDirection(event.clientX - this.touchStart.x, event.clientY - this.touchStart.y);
      this.touchStart = null;
      if (direction !== null) this.move(direction);
    });
    this.viewport.addEventListener("pointercancel", () => {
      this.touchStart = null;
    });
    new ResizeObserver(() => this.fit()).observe(this.viewport);
  }

  private onKey(event: KeyboardEvent): void {
    if (event.target instanceof HTMLTextAreaElement || event.altKey) return;
    const direction = ARROWS[event.key];
    const onBoard = event.target === this.viewport;
    if (direction !== undefined) this.move(direction);
    else if (event.key === " " && onBoard) this.play(() => this.engine.reset(), null);
    else if ((event.key === "u" && !event.ctrlKey && !event.metaKey) || (event.key === "z" && (event.ctrlKey || event.metaKey))) this.undo();
    else if (event.key === "+" || event.key === "=") this.setZoom(this.zoom + 1);
    else if (event.key === "-") this.setZoom(this.zoom - 1);
    else return;
    event.preventDefault();
  }

  /** Starts GAME at the largest zoom that shows it whole. */
  open(game: Game): void {
    this.game = game;
    this.command.textContent = `./my_sokoban_bonus ${game.file}`;
    this.viewport.setAttribute("aria-label", `Game board: ${game.title}`);
    this.lastStatus = "playing";
    this.shownResult = "";
    const loaded = this.engine.load(game.file, game.map);
    if (!loaded.ok) throw new Error(loaded.message);
    const map = this.engine.snapshot();
    this.zoom = fittingZoom(this.viewport.clientWidth, this.viewport.clientHeight, map.width, map.height);
    this.fit();
    this.say(`${game.title}: ${map.boxes} ${map.boxes === 1 ? "box" : "boxes"} to bring to storage.`);
  }

  focus(): void {
    this.viewport.focus({ preventScroll: true });
  }

  /** Tells the C code the size of the terminal, as a terminal does on a resize. */
  private fit(): void {
    if (this.game === null) return;
    const grid = gridSize(this.viewport.clientWidth, this.viewport.clientHeight, this.zoom);
    this.engine.resize(grid.lines, grid.cols);
    this.refresh("redrawn", null);
  }

  private setZoom(zoom: number): void {
    const next = clampZoom(zoom);
    if (next === this.zoom) return;
    this.zoom = next;
    this.fit();
    const state = this.engine.snapshot();
    this.say(state.fits ? `Zoom ${ZOOMS[this.zoom]} pixels.` : "Too large to fit: the game asks to enlarge the terminal. Zoom out.");
  }

  move(direction: Direction): void {
    this.play(() => this.engine.move(direction), direction);
  }

  private undo(): void {
    if (this.engine.undo()) this.refresh("redrawn", null, "Undone.");
  }

  private play(action: () => PlayEvent, direction: Direction | null): void {
    if (this.game === null) return;
    const event = action();
    this.refresh(event, direction);
  }

  private refresh(event: PlayEvent, direction: Direction | null, said?: string): void {
    const state = this.engine.snapshot();
    this.board.render(state, ZOOMS[this.zoom] ?? DEFAULT_ZOOM);
    this.size.textContent = `${state.cols}×${state.lines}`;
    this.size.setAttribute("aria-label", `terminal of ${state.cols} columns and ${state.lines} lines`);
    this.stats.moves.value.textContent = String(state.moves);
    this.stats.pushes.value.textContent = String(state.pushes);
    this.stats.stored.value.textContent = `${state.stored}/${state.boxes}`;
    this.showResult(state);
    this.stats.best.value.textContent = String(this.game?.best ?? "none");
    this.stats.fewest.value.textContent = String(this.game?.fewest ?? "unknown");
    this.undoButton.disabled = !state.canUndo;
    this.zoomOut.disabled = this.zoom === 0;
    this.zoomIn.disabled = this.zoom === ZOOMS.length - 1;
    this.element.classList.toggle("game--hidden-map", !state.fits);
    if (event === "blocked") this.bump();
    const text = said ?? announce(event, direction, state);
    if (text !== "") this.say(text);
  }

  private bump(): void {
    this.viewport.classList.remove("is-blocked");
    void this.viewport.offsetWidth;
    this.viewport.classList.add("is-blocked");
  }

  private say(text: string): void {
    this.status.textContent = text;
  }

  /** The end of the game, as the binary would end it: its exit status, and what it means. */
  private showResult(state: Snapshot): void {
    const game = this.game;
    if (game === null) return;
    if (state.status === "solved" && this.lastStatus !== "solved") this.game = { ...game, best: this.events.solved(game, state.moves) };
    this.lastStatus = state.status;
    const shown = state.exitStatus === null ? "" : `${state.status} ${state.moves} ${state.loss?.reason ?? ""}`;
    if (shown === this.shownResult) return;
    this.shownResult = shown;
    this.result.hidden = shown === "";
    this.result.replaceChildren(...(shown === "" ? [] : this.resultContent(state, game.fewest)));
    this.result.className = `result result--${state.status}`;
  }

  private resultContent(state: Snapshot, fewest: number | null): HTMLElement[] {
    const solved = state.status === "solved";
    const best = fewest === null ? "" : state.moves === fewest ? " The fewest possible." : ` The fewest possible is ${fewest}.`;
    const action = (label: string, name: string, primary: boolean): HTMLButtonElement => {
      const element = h("button", { type: "button", class: primary ? "button button--primary" : "button" }, label);
      element.addEventListener("click", () => this.onResultAction(name));
      return element;
    };
    return [
      h("p", { class: "result__exit" }, h("code", {}, "$ echo $?"), h("code", { class: "result__code" }, String(state.exitStatus))),
      h(
        "p",
        { class: "result__text" },
        solved
          ? `Solved in ${state.moves} ${state.moves === 1 ? "move" : "moves"}.${best} my_sokoban_bonus exits with 0.`
          : `${state.loss?.reason ?? "No box can move any more."} The game is lost: my_sokoban_bonus exits with 1. Undo or restart to play on.`,
      ),
      h(
        "div",
        { class: "result__actions" },
        ...(solved ? [action("Next level", "next", true), action("Play again", "reset", false)] : [action("Undo the last move", "undo", true), action("Restart", "reset", false)]),
      ),
    ];
  }

  private onResultAction(action: string): void {
    if (action === "next") this.events.next();
    else if (action === "undo") this.undo();
    else this.play(() => this.engine.reset(), null);
    if (action !== "next") this.focus();
  }
}
