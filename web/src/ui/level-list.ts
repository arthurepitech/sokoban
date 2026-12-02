import type { Level } from "../core/levels";
import type { Progress } from "../core/progress";
import { h } from "./dom";
import { icon } from "./icons";

interface LevelListEvents {
  choose(index: number): void;
  forget(): void;
}

/** The levels, with what this browser remembers of each: solved or not, best moves. */
export class LevelList {
  readonly element: HTMLElement;
  private readonly list = h("ol", { class: "levels" });
  private readonly summary = h("p", { class: "levels__summary" });
  private readonly note = h("p", { class: "levels__note" }, "Progress stays in this browser, nowhere else.");

  constructor(
    private readonly levels: readonly Level[],
    private readonly events: LevelListEvents,
  ) {
    const forget = h("button", { type: "button", class: "button button--ghost levels__forget" }, "Forget my progress");
    forget.addEventListener("click", () => this.events.forget());
    this.element = h("nav", { class: "levels-panel", "aria-label": "Levels" }, h("div", { class: "levels__head" }, h("h3", {}, "Levels"), this.summary), this.list, this.note, forget);
  }

  render(progress: Progress, current: number | null, saved: boolean): void {
    const solved = this.levels.filter((level) => progress[level.file] !== undefined).length;
    this.summary.textContent = `${solved} of ${this.levels.length} solved`;
    this.note.textContent = saved ? "Progress stays in this browser, nowhere else." : "This browser does not keep data for this page: progress lasts until it closes.";
    this.list.replaceChildren(
      ...this.levels.map((level, index) => {
        const best = progress[level.file]?.best;
        const item = h(
          "button",
          { type: "button", class: `level${best === undefined ? "" : " level--solved"}`, "aria-current": index === current ? "true" : "false" },
          h("span", { class: "level__number" }, String(index + 1).padStart(2, "0")),
          h("span", { class: "level__name" }, level.name),
          h(
            "span",
            { class: "level__score" },
            best === undefined ? `fewest ${level.solution.length}` : `best ${best} of ${level.solution.length}`,
          ),
          best === undefined ? null : h("span", { class: "level__done" }, icon("check", 16), h("span", { class: "visually-hidden" }, "solved")),
        );
        item.addEventListener("click", () => this.events.choose(index));
        return h("li", {}, item);
      }),
    );
  }
}
