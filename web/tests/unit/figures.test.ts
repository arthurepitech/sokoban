import { readFileSync } from "node:fs";
import { describe, expect, it } from "vitest";
import { check, distinctPlaywrightTests, markedFiles, marks, staticFacts, suiteFacts } from "../../scripts/figures";

const read = (path: string): string => readFileSync(new URL(`../../../${path}`, import.meta.url), "utf8");

const counts = { criterion: 122, pytest: 62, vitest: 125, playwright: 27, lines: 99.6, branches: 96.6, functions: 24 };

describe("the figures of the page and the READMEs", () => {
  const facts = staticFacts();
  const repository = new Set(Object.keys(facts));

  it.each(markedFiles())("%s states what the repository says", (path) => {
    expect(check(read(path), facts, repository).problems).toEqual([]);
  });

  it("marks only figures the script can work out", () => {
    const known = new Set([...repository, ...Object.keys(suiteFacts(counts))]);
    const unknown = markedFiles().flatMap((path) => marks(read(path)).flatMap((mark) => (known.has(mark.name) ? [] : [`${path}: ${mark.name}`])));
    expect(unknown).toEqual([]);
  });

  it("puts a wrong figure right, in HTML and in Markdown", () => {
    const text = '<strong data-figure="levels">12</strong> and <!-- figure:budget -->9<!-- /figure --> and <b data-figure="search">758</b>';
    const checked = check(text, { levels: "14", budget: "1,000", search: "758" });
    expect(checked.text).toBe('<strong data-figure="levels">14</strong> and <!-- figure:budget -->1,000<!-- /figure --> and <b data-figure="search">758</b>');
    expect(checked.problems).toEqual(['budget: "9", should be "1,000"', 'levels: "12", should be "14"']);
    expect(check('<i data-figure="nothing">1</i>', {}).problems).toEqual(['unknown figure "nothing"']);
  });

  it("adds the suites up, each test once, and rounds coverage down", () => {
    expect(suiteFacts(counts)).toMatchObject({ tests: "336", criterion: "122", "coverage-lines": "99%", "coverage-branches": "96%", functions: "24" });
  });

  it("counts a Playwright test once, whatever the devices it runs on", () => {
    const listing = ["Listing tests:", "  [desktop] › game.spec.ts:38:3 › the game › opens", "  [pixel-7] › game.spec.ts:38:3 › the game › opens", "  [desktop] › game.spec.ts:57:3 › the game › loses", "Total: 3 tests in 1 file"].join("\n");
    expect(distinctPlaywrightTests(listing)).toBe(2);
  });
});
