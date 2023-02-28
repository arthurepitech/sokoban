import "@fontsource-variable/inter";
import "@fontsource/jetbrains-mono/latin-400.css";
import "@fontsource/jetbrains-mono/latin-700.css";
import "./styles/main.css";
import allowedText from "../../subject/allowed-functions.txt?raw";
import levelData from "./generated/levels.json";
import { loadEngine } from "./core/browser-loader";
import type { Engine } from "./core/engine";
import { isLevel, type Level } from "./core/levels";
import { browserStore, readProgress, recordSolve, saveProgress, type Progress } from "./core/progress";
import { parseAllowed, subjectCheck } from "./subject/recording";
import { h } from "./ui/dom";
import { GameView, type Game } from "./ui/game-view";
import { LevelList } from "./ui/level-list";
import { MapLoader } from "./ui/map-loader";
import { renderAllowed, renderSubjectCheck } from "./ui/subject-check";

/** What CI recorded on the compiled binary, embedded by the build of the same run when there is one. */
const recordings = import.meta.glob<unknown>("./generated/functions.json", { eager: true, import: "default" });

const LEVELS: Level[] = (levelData as unknown[]).filter(isLevel);

function showSubjectRules(): void {
  document.querySelector("#subject-allowed")?.replaceChildren(renderAllowed(parseAllowed(allowedText)));
  const check = subjectCheck(recordings["./generated/functions.json"], import.meta.env.VITE_COMMIT);
  document.querySelector("#subject-check")?.replaceChildren(renderSubjectCheck(check));
}

class App {
  private readonly store = browserStore();
  private progress: Progress = readProgress(this.store);
  private saved = this.store !== null;
  private current: number | null = null;
  private readonly view: GameView;
  private readonly list: LevelList;
  private readonly loader: MapLoader;

  constructor(
    private readonly engine: Engine,
    root: HTMLElement,
  ) {
    this.view = new GameView(engine, { solved: (game, moves) => this.solved(game, moves), next: () => this.next() });
    this.list = new LevelList(LEVELS, { choose: (index) => this.choose(index, true), forget: () => this.forget() });
    this.loader = new MapLoader({ play: (text) => this.playCustom(text) });
    root.replaceChildren(this.list.element, this.view.element, this.loader.element);
    root.removeAttribute("aria-busy");
  }

  private gameOf(index: number): Game | null {
    const level = LEVELS[index];
    if (level === undefined) return null;
    return { title: `Level ${index + 1}, ${level.name}`, file: level.file, map: level.map, fewest: level.solution.length, best: this.progress[level.file]?.best ?? null };
  }

  choose(index: number, focus: boolean): void {
    const game = this.gameOf(index);
    if (game === null) return;
    this.current = index;
    this.view.open(game);
    this.list.render(this.progress, this.current, this.saved);
    if (focus) this.view.focus();
  }

  private next(): void {
    this.choose(this.current === null ? 0 : (this.current + 1) % LEVELS.length, true);
  }

  private solved(game: Game, moves: number): number | null {
    if (this.current === null || LEVELS[this.current]?.file !== game.file) return null;
    const { progress, best } = recordSolve(this.progress, game.file, moves);
    if (best) {
      this.progress = progress;
      this.saved = saveProgress(this.store, progress);
    }
    this.list.render(this.progress, this.current, this.saved);
    return this.progress[game.file]?.best ?? null;
  }

  private forget(): void {
    this.progress = {};
    this.saved = saveProgress(this.store, this.progress);
    this.list.render(this.progress, this.current, this.saved);
  }

  /** The map goes through the same C reader as a level; a refusal leaves the game as it was. */
  private playCustom(text: string): string | null {
    const checked = this.engine.check("your_map", text);
    if (!checked.ok) return checked.message;
    this.current = null;
    this.view.open({ title: "Your map", file: "your_map", map: text, fewest: null, best: null });
    this.list.render(this.progress, null, this.saved);
    this.view.focus();
    return null;
  }
}

function showStartError(root: HTMLElement, error: unknown): void {
  root.removeAttribute("aria-busy");
  root.replaceChildren(
    h(
      "p",
      { class: "start-error", role: "alert" },
      `The game could not start: ${error instanceof Error ? error.message : String(error)}. Reload the page to try again.`,
    ),
  );
}

async function start(): Promise<void> {
  const root = document.querySelector<HTMLElement>("#play-app");
  if (root === null) return;
  try {
    const app = new App(await loadEngine(), root);
    app.choose(0, false);
  } catch (error) {
    showStartError(root, error);
  }
}

showSubjectRules();
void start();
