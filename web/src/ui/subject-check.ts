import { shortSha, summary, type AllowedList, type ImportedSymbol, type Imports, type Recording, type SubjectCheck } from "../subject/recording";
import { h } from "./dom";

const ACTIONS_URL = "https://github.com/arthurepitech/sokoban/actions/workflows/ci.yml";

const BADGES: Record<SubjectCheck["state"], string> = {
  verified: "Verified",
  failed: "Check failed",
  "other-commit": "Not this version",
  "unknown-build": "Not verified",
  missing: "Not recorded",
};

function reason(check: SubjectCheck): string {
  switch (check.state) {
    case "verified":
      return `Recorded by CI on commit ${shortSha(check.recording.commit)}, the commit this site is built from.`;
    case "failed":
      return "The last recording found functions, libraries or Makefile rules the subject does not allow.";
    case "other-commit":
      return `This recording comes from commit ${shortSha(check.recording.commit)}, the site from commit ${shortSha(check.buildCommit)}: it does not prove this version.`;
    case "unknown-build":
      return `This site was built outside CI, so it cannot tell whether the recording of commit ${shortSha(check.recording.commit)} matches its code.`;
    case "missing":
      return "This build carries no recording of the check: it was built outside CI, or the recording could not be read.";
  }
}

const libraryLabel = (library: string): string => (library.startsWith("libc.") ? "C library" : "ncurses");

function symbolItem(entry: ImportedSymbol): HTMLElement {
  return h(
    "li",
    { class: `fn ${entry.authorized ? "fn--allowed" : "fn--refused"}` },
    h("code", { class: "fn__name" }, entry.name),
    h("span", { class: "fn__only" }, libraryLabel(entry.library)),
    h("span", { class: "fn__verdict" }, entry.authorized ? "authorized" : "not authorized"),
  );
}

function built(recording: Recording): string {
  const image = recording.image === "" ? "" : ` in ${recording.image.split("@")[0]} (pinned by digest)`;
  return `${recording.binary}, built with the project's Makefile on ${recording.runner}${image}, ${recording.compiler}.`;
}

/** The bonus build, the one this page runs: its imports, checked against the same list. */
function bonusDetails(bonus: Imports | null): HTMLElement[] {
  if (bonus === null) return [];
  return [
    h("h4", {}, `${bonus.binary}, the build this page runs`),
    h("p", { class: "check__summary" }, `${summary(bonus)}.`),
    h("ul", { class: "check__functions", "aria-label": `Functions imported by ${bonus.binary}` }, ...bonus.functions.map(symbolItem)),
  ];
}

function details(recording: Recording): HTMLElement[] {
  return [
    h("p", { class: "check__meta" }, built(recording)),
    h("p", { class: "check__summary" }, `${summary(recording)}.`),
    h("ul", { class: "check__functions", "aria-label": "Imported functions" }, ...recording.functions.map(symbolItem)),
    h("h4", {}, "Makefile rules, each run in CI"),
    h(
      "ul",
      { class: "check__rules", "aria-label": "Makefile rules" },
      ...recording.makefile.map((rule) =>
        h("li", { class: `fn ${rule.works ? "fn--allowed" : "fn--refused"}` }, h("code", { class: "fn__name" }, rule.rule), h("span", { class: "fn__verdict" }, rule.works ? "works" : "fails")),
      ),
    ),
    ...bonusDetails(recording.bonus),
    h("h4", {}, "Variables, not calls"),
    h("p", { class: "check__note" }, "The screen and its size, the terminal description and the standard streams the game hands to ncurses: data the program reads, not functions it calls."),
    h("ul", { class: "tags", "aria-label": "Imported variables" }, ...recording.variables.map((entry) => h("li", { class: "tag" }, entry.name))),
    h("h4", {}, "Added by the compiler and the C start-up code"),
    h("p", { class: "check__note" }, "The code that starts and stops every C program imports these: they are not calls made by the code of the project."),
    h("ul", { class: "tags", "aria-label": "Start-up symbols" }, ...recording.startup.map((name) => h("li", { class: "tag" }, name))),
  ];
}

/** The functions the subject lists besides ncurses, from subject/allowed-functions.txt. */
export function renderAllowed(allowed: AllowedList): HTMLElement {
  return h("ul", { class: "tags", "aria-label": "Functions of the C library the subject allows" }, ...allowed.functions.map((name) => h("li", { class: "tag" }, name)));
}

/** The "Checked on every push" card: what CI saw in the compiled binary, and how far it proves this page. */
export function renderSubjectCheck(check: SubjectCheck): HTMLElement {
  const tone = check.state === "verified" ? "ok" : check.state === "failed" ? "error" : "warn";
  return h(
    "div",
    { class: `check check--${tone}`, "data-state": check.state },
    h("p", { class: "check__status" }, h("span", { class: "check__badge" }, BADGES[check.state]), h("span", {}, reason(check))),
    ...(check.state === "missing" ? [] : details(check.recording)),
    check.state === "verified" ? null : h("a", { class: "check__link", href: ACTIONS_URL, target: "_blank", rel: "noopener noreferrer" }, "See the checks of the latest commits"),
  );
}
