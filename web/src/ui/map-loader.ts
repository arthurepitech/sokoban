import { EXAMPLE_MAP, INVALID_MAP } from "../core/examples";
import { h } from "./dom";

interface MapLoaderEvents {
  /** Returns the message of my_sokoban_bonus when it refuses the map, null when it plays it. */
  play(text: string): string | null;
}

/** Paste a map; the C code reads it, with the checks and messages of the binary. */
export class MapLoader {
  readonly element: HTMLElement;
  private readonly input = h("textarea", { class: "loader__input", rows: "8", spellcheck: "false", autocomplete: "off", autocapitalize: "off", "aria-label": "Your map", "aria-describedby": "loader-help" });
  private readonly output = h("div", { class: "loader__output", role: "status", "aria-live": "polite" });

  constructor(private readonly events: MapLoaderEvents) {
    const play = h("button", { type: "button", class: "button button--primary" }, "Play this map");
    play.addEventListener("click", () => this.submit());
    const example = h("button", { type: "button", class: "button" }, "Example");
    example.addEventListener("click", () => this.fill(EXAMPLE_MAP));
    const invalid = h("button", { type: "button", class: "button" }, "An invalid one");
    invalid.addEventListener("click", () => this.fill(INVALID_MAP));
    this.input.value = EXAMPLE_MAP;
    this.element = h(
      "section",
      { class: "loader", "aria-labelledby": "loader-title" },
      h("h3", { id: "loader-title" }, "Your own map"),
      h("p", { id: "loader-help", class: "loader__help" }, "Walls #, the player P, boxes X, storage locations O, spaces for the floor. The C code of my_sokoban_bonus reads it: the checks and messages of the terminal."),
      this.input,
      h("div", { class: "loader__actions" }, play, example, invalid),
      this.output,
    );
  }

  private fill(text: string): void {
    this.input.value = text;
    this.input.focus();
  }

  private submit(): void {
    const message = this.events.play(this.input.value);
    if (message === null) {
      this.output.replaceChildren(h("p", { class: "loader__ok" }, "Valid: it is on the board above."));
      return;
    }
    this.output.replaceChildren(
      h(
        "pre",
        { class: "loader__error" },
        h("span", { class: "t-prompt" }, "$ "),
        "./my_sokoban_bonus your_map\n",
        h("span", { class: "t-error" }, message),
        h("span", { class: "t-dim" }, "exit status 84"),
      ),
    );
  }
}
