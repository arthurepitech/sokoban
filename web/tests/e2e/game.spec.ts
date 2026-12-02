import { expect, test, type Page } from "@playwright/test";

const SUBJECT_URL = "https://github.com/Studio-17/Epitech-Subjects/blob/main/Semester-1/B-PSU-100/My_sokoban/My_sokoban/B-PSU-100_my_sokoban.pdf";
const board = (page: Page) => page.getByRole("application", { name: /Game board/ });
const status = (page: Page) => page.locator(".game__status");
const result = (page: Page) => page.locator(".result");
const stat = (page: Page, label: string) => page.locator(".stat", { hasText: label }).locator("dd");
const subjectLink = (page: Page) => page.getByRole("list", { name: "Elsewhere" }).getByRole("link").first();

/** The C screen as lines of text, read from the cells of the board. */
async function screen(page: Page): Promise<string[]> {
  return page.locator(".board").evaluate((element) => {
    const cols = Number(getComputedStyle(element).getPropertyValue("--cols"));
    const chars = [...element.children].map((cell) => cell.textContent || " ");
    const lines: string[] = [];
    for (let i = 0; i < chars.length; i += cols) lines.push(chars.slice(i, i + cols).join("").trimEnd());
    return lines.filter((line) => line !== "");
  }).then((lines) => {
    const margin = Math.min(...lines.map((line) => line.length - line.trimStart().length));
    return lines.map((line) => line.slice(margin));
  });
}

async function press(page: Page, keys: string[]): Promise<void> {
  await board(page).focus();
  for (const key of keys) await page.keyboard.press(key);
}

const KEYS: Record<string, string> = { u: "ArrowUp", d: "ArrowDown", l: "ArrowLeft", r: "ArrowRight" };
const keysOf = (moves: string) => [...moves.toLowerCase()].map((move) => KEYS[move] ?? move);

test.beforeEach(async ({ page }) => {
  await page.goto("/");
  await expect(page.locator(".terminal__command")).toHaveText("./my_sokoban_bonus 01.txt");
});

test.describe("the game", () => {
  test("opens on the first level, drawn by the C code", async ({ page }) => {
    expect(await screen(page)).toEqual(["########", "#      #", "# P X  #", "#    O #", "########"]);
    await expect(status(page)).toHaveText("Level 1, First crate: 1 box to bring to storage.");
    await expect(page.getByRole("button", { name: /First crate/ })).toHaveAttribute("aria-current", "true");
  });

  test("plays with the arrow keys and shows the exit status of a win", async ({ page }) => {
    await press(page, keysOf("rR"));
    await expect(status(page)).toHaveText("Pushed a box right. 0 of 1 box on storage.");
    await expect(stat(page, "Moves")).toHaveText("2");
    await press(page, keysOf("urD"));
    await expect(result(page)).toContainText("Solved in 5 moves. The fewest possible. my_sokoban_bonus exits with 0.");
    await expect(result(page).locator(".result__code")).toHaveText("0");
    await expect(page.getByRole("button", { name: /First crate/ })).toContainText("best 5 of 5");
    await page.reload();
    await expect(page.getByRole("button", { name: /First crate/ })).toContainText("best 5 of 5");
    await expect(page.locator(".levels__summary")).toHaveText("1 of 14 solved");
  });

  test("a hopeless push ends the game at once, marks why, and undo or restart play on", async ({ page }) => {
    const reason = "This box is against a wall with no storage along it: it can never reach one.";
    await press(page, keysOf("rrR"));
    await expect(result(page)).toContainText(`${reason} The game is lost: my_sokoban_bonus exits with 1.`);
    await expect(result(page).locator(".result__code")).toHaveText("1");
    await expect(status(page)).toHaveText(`Pushed a box right. 0 of 1 box on storage. Lost: ${reason} my_sokoban_bonus exits with status 1.`);
    await expect(page.locator(".board .t-mark--box")).toHaveCount(1);
    await expect(page.locator(".board .t-mark--square")).toHaveCount(2);
    await press(page, ["ArrowUp", "ArrowLeft"]);
    await expect(stat(page, "Moves")).toHaveText("3");
    await result(page).getByRole("button", { name: "Undo the last move" }).click();
    await expect(result(page)).toBeHidden();
    await expect(stat(page, "Moves")).toHaveText("2");
    await expect(page.locator(".board .t-mark")).toHaveCount(0);
    await press(page, ["ArrowRight"]);
    await expect(result(page)).toBeVisible();
    await result(page).getByRole("button", { name: "Restart" }).click();
    await expect(result(page)).toBeHidden();
    await expect(stat(page, "Moves")).toHaveText("0");
    await expect(page.locator(".board .t-mark")).toHaveCount(0);
  });

  test("space resets the level", async ({ page }) => {
    await press(page, keysOf("rr"));
    await expect(stat(page, "Moves")).toHaveText("2");
    await press(page, [" "]);
    await expect(stat(page, "Moves")).toHaveText("0");
    await expect(status(page)).toHaveText("Reset. 0 of 1 box on storage.");
    expect(await screen(page)).toContain("# P X  #");
  });

  test("the on-screen pad and swipes move the player", async ({ page }) => {
    await page.getByRole("button", { name: "Move right" }).click();
    await expect(stat(page, "Moves")).toHaveText("1");
    await board(page).scrollIntoViewIfNeeded();
    const box = await board(page).boundingBox();
    if (box === null) throw new Error("no board");
    const y = box.y + box.height / 2;
    await page.mouse.move(box.x + box.width / 2, y);
    await page.mouse.down();
    await page.mouse.move(box.x + box.width / 2 + 80, y, { steps: 4 });
    await page.mouse.up();
    await expect(stat(page, "Moves")).toHaveText("2");
    await expect(status(page)).toHaveText("Pushed a box right. 0 of 1 box on storage.");
  });

  test("the controls and the pad are at least 44 px", async ({ page }) => {
    for (const control of await page.locator(".control, .pad__key, .level").all()) {
      const size = await control.boundingBox();
      expect(size?.width).toBeGreaterThanOrEqual(44);
      expect(size?.height).toBeGreaterThanOrEqual(44);
    }
  });

  test("another level from the list", async ({ page }) => {
    await page.getByRole("button", { name: /Turntable/ }).click();
    await expect(page.locator(".terminal__command")).toHaveText("./my_sokoban_bonus 06.txt");
    await expect(board(page)).toBeFocused();
    expect(await screen(page)).toEqual(["#######", "#  O  #", "# #X# #", "#OXPX #", "# # # #", "#  O  #", "#######"]);
  });
});

test.describe("a terminal too small for the map", () => {
  test("zooming in until the map does not fit shows the message of the C code", async ({ page }) => {
    const wide = `${"#".repeat(20)}\n#P X${" ".repeat(14)}O#\n${"#".repeat(20)}\n`;
    await page.getByRole("textbox", { name: "Your map" }).fill(wide);
    await page.getByRole("button", { name: "Play this map" }).click();
    await expect(page.locator(".terminal__command")).toHaveText("./my_sokoban_bonus your_map");
    const zoomIn = page.getByRole("button", { name: "Zoom in (+)" });
    while (await page.locator(".board--message").count() === 0) await zoomIn.click();
    const message = (await screen(page)).map((line) => line.trim()).join(" ");
    expect(message).toContain("Please enlarge");
    expect(message).toContain("The map needs 20 columns and 3 lines.");
    await press(page, ["ArrowRight"]);
    await expect(stat(page, "Moves")).toHaveText("0");
    await page.getByRole("button", { name: "Zoom out (-)" }).click();
    await expect(page.locator(".board--message")).toHaveCount(0);
  });
});

test.describe("your own map", () => {
  test("is refused with the message and exit status of the binary", async ({ page }) => {
    await press(page, keysOf("r"));
    await page.getByRole("button", { name: "An invalid one" }).click();
    await page.getByRole("button", { name: "Play this map" }).click();
    const output = page.locator(".loader__error");
    await expect(output).toContainText("my_sokoban_bonus: your_map: line 2, column 4: 'x' is not allowed: a map holds only spaces, newlines, '#', 'X', 'O' and 'P'");
    await expect(output).toContainText("exit status 84");
    await expect(page.locator(".terminal__command")).toHaveText("./my_sokoban_bonus 01.txt");
    await expect(stat(page, "Moves")).toHaveText("1");
  });

  test("is played when valid", async ({ page }) => {
    await page.getByRole("button", { name: "Example" }).click();
    await page.getByRole("button", { name: "Play this map" }).click();
    await expect(page.locator(".loader__ok")).toHaveText("Valid: it is on the board above.");
    await expect(board(page)).toHaveAccessibleName("Game board: Your map");
    await expect(stat(page, "Fewest")).toHaveText("unknown");
  });
});

test.describe("messy maps", () => {
  const paste = async (page: Page, text: string) => {
    await page.getByRole("textbox", { name: "Your map" }).fill(text);
    await page.getByRole("button", { name: "Play this map" }).click();
  };

  test("a messy map is drawn as the clean map it holds", async ({ page }) => {
    await paste(page, "\n   \n    #####      ####\n    #P  ####   #  #  \n    # X  O #   ####\n    ########\n\n      ###\n");
    await expect(page.locator(".terminal__command")).toHaveText("./my_sokoban_bonus your_map");
    expect(await screen(page)).toEqual(["#####", "#P  ####", "# X  O #", "########"]);
    await expect(stat(page, "On storage")).toHaveText("0/1");
  });

  test("a map the player could walk off is refused with where", async ({ page }) => {
    await paste(page, "  #####\n  #P XO \n  #####\n");
    await expect(page.locator(".loader__error")).toContainText("my_sokoban_bonus: your_map: line 2, column 8: the map is not closed: the player can walk off it here");
    await expect(page.locator(".terminal__command")).toHaveText("./my_sokoban_bonus 01.txt");
  });

  test("a box in a room closed by walls is refused with where", async ({ page }) => {
    await paste(page, "########\n#P XO# #\n#    #X#\n########\n");
    await expect(page.locator(".loader__error")).toContainText("line 3, column 7: the player can never reach this box 'X': it is in a room closed by walls");
    await expect(page.locator(".loader__error")).toContainText("exit status 84");
  });
});

test.describe("the subject's rules", () => {
  test("come first, right after the introduction", async ({ page }) => {
    const sections = await page.locator("main > section.section").evaluateAll((all) => all.map((section) => section.id));
    expect(sections[0]).toBe("rules");
    expect(sections.indexOf("play")).toBeGreaterThan(0);
  });

  test("the header links to the subject first, in a new tab", async ({ page }) => {
    const link = subjectLink(page);
    await expect(link).toHaveAccessibleName("The Epitech subject: PDF in Studio-17/Epitech-Subjects on GitHub");
    await expect(link).toHaveAttribute("href", SUBJECT_URL);
    await expect(link).toHaveAttribute("target", "_blank");
    await expect(link).toHaveAttribute("rel", "noopener noreferrer");
    expect((await link.boundingBox())?.height).toBe(44);
    const links = page.getByRole("list", { name: "Elsewhere" }).getByRole("link");
    await expect(links.nth(1)).toHaveAttribute("href", "https://github.com/arthurepitech/sokoban");
    await expect(links.nth(2)).toHaveAttribute("href", "https://www.linkedin.com/in/arthur-dossantos-tech/");
  });

  test("list the functions the subject allows, and never claim an unproven check", async ({ page }) => {
    await expect(page.getByRole("list", { name: "Functions of the C library the subject allows" }).getByRole("listitem")).toHaveCount(19);
    const check = page.locator("#subject-check .check");
    const state = await check.getAttribute("data-state");
    if (state !== "verified") await expect(check.locator(".check__badge")).not.toHaveText("Verified");
    else await expect(check).toContainText("all authorized by the subject");
  });
});

test.describe("on a phone", () => {
  test.skip(({ isMobile }) => !isMobile, "phones only");

  test("shows only the icon of the Subject button, with its full name kept", async ({ page }) => {
    await page.setViewportSize({ width: 360, height: 780 });
    const box = await subjectLink(page).boundingBox();
    expect(box?.width).toBe(44);
    await expect(subjectLink(page)).toHaveAccessibleName("The Epitech subject: PDF in Studio-17/Epitech-Subjects on GitHub");
  });

  test("never scrolls sideways", async ({ page }) => {
    for (const width of [320, 360, 393]) {
      await page.setViewportSize({ width, height: 800 });
      expect(await page.evaluate(() => document.documentElement.scrollWidth - window.innerWidth)).toBeLessThanOrEqual(0);
    }
  });
});

test("respects reduced motion", async ({ page }) => {
  await page.emulateMedia({ reducedMotion: "reduce" });
  await press(page, keysOf("rRur"));
  await press(page, ["ArrowDown"]);
  const animation = await page.locator(".t-box--stored").evaluate((cell) => getComputedStyle(cell, "::before").animationName);
  expect(animation).toBe("none");
});

// The policy of the production server: no inline script or style, nothing from elsewhere.
const CSP =
  "default-src 'self'; script-src 'self' 'wasm-unsafe-eval'; style-src 'self'; img-src 'self' data:; font-src 'self'; " +
  "connect-src 'self'; object-src 'none'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'";

test("works under the Content Security Policy of the server", async ({ page }) => {
  const violations: string[] = [];
  page.on("console", (message) => {
    if (/Content Security Policy|Refused to/.test(message.text())) violations.push(message.text());
  });
  await page.route("**/*", async (route) => {
    const response = await route.fetch();
    await route.fulfill({ response, headers: { ...response.headers(), "content-security-policy": CSP } });
  });
  await page.goto("/");
  await expect(page.locator(".terminal__command")).toHaveText("./my_sokoban_bonus 01.txt");
  await press(page, keysOf("rRurD"));
  await expect(result(page).locator(".result__code")).toHaveText("0");
  expect(violations).toEqual([]);
});

test.describe("third-party software", () => {
  const headerLinks = (page: Page) =>
    page.getByRole("list", { name: "Elsewhere" }).getByRole("link").evaluateAll((links) => links.map((link) => [link.getAttribute("href"), link.getAttribute("aria-label")]));

  test("the footer links to what the page ships, with the licence texts", async ({ page }) => {
    await page.getByRole("contentinfo").getByRole("link", { name: "Third-party software" }).click();
    await expect(page).toHaveURL(/third-party\.html$/);
    await expect(page.getByRole("heading", { level: 1 })).toHaveText("Third-party software");
    for (const name of ["Emscripten runtime", "musl libc", "dlmalloc", "@fontsource/jetbrains-mono", "rolldown", "vite"])
      await expect(page.getByRole("main").getByRole("link", { name, exact: true })).toBeVisible();
    await expect(page.locator("#emscripten-runtime pre")).toContainText("Permission is hereby granted");
    await expect(page.locator("#fontsource-jetbrains-mono pre")).toContainText("SIL OPEN FONT LICENSE");
  });

  test("renders the header with the home page's fonts, without a script", async ({ page }) => {
    const header = async (path: string) => {
      await page.goto(path);
      await page.evaluate(() => document.fonts.ready);
      return page.locator(".brand__name").evaluate((name) => {
        const style = getComputedStyle(name);
        const loaded = [...document.fonts].filter((face) => face.status === "loaded").map((face) => face.family.replace(/"/g, ""));
        return { family: style.fontFamily, size: style.fontSize, weight: style.fontWeight, width: name.getBoundingClientRect().width, inter: loaded.includes("Inter Variable") };
      });
    };
    const home = await header("/");
    expect(home.inter).toBe(true);
    expect(await header("/third-party.html")).toEqual(home);
    await expect(page.locator("script")).toHaveCount(0);
  });

  test("keeps the full header, and the back row under it at the left of the content", async ({ page }) => {
    const home = await headerLinks(page);
    await page.goto("/third-party.html");
    expect(await headerLinks(page)).toEqual(home);
    const back = page.getByRole("link", { name: "Back to the game" });
    await expect(page.locator(".page > *").first()).toHaveClass("back-row");
    const [header, button, content] = await Promise.all([page.locator(".topbar").boundingBox(), back.boundingBox(), page.getByRole("main").boundingBox()]);
    expect(button?.x).toBe(content?.x);
    expect(button?.y).toBeGreaterThan((header?.y ?? 0) + (header?.height ?? 0));
    expect(button?.y).toBeLessThan(content?.y ?? 0);
    expect(button?.height).toBe(44);
    await back.click();
    await expect(page.locator(".terminal__command")).toHaveText("./my_sokoban_bonus 01.txt");
  });
});

test.describe("third-party software on small screens", () => {
  for (const width of [360, 320]) {
    test.describe(`${width} px wide`, () => {
      test.use({ viewport: { width, height: 740 } });

      test("shows the header, the back row, and no sideways scrolling", async ({ page }) => {
        await page.goto("/third-party.html");
        for (const name of [/The Epitech subject/, /Source code on GitHub/, /on LinkedIn/]) await expect(page.getByRole("link", { name })).toBeVisible();
        const back = page.getByRole("link", { name: "Back to the game" });
        await expect(back).toBeVisible();
        const box = await back.boundingBox();
        expect(box?.height).toBe(44);
        // Under 360 px only the icon shows, in a 44 px square; the name stays.
        if (width < 360) expect(box?.width).toBe(44);
        else await expect(back.getByText("Back", { exact: true })).toBeVisible();
        expect(await page.evaluate(() => document.documentElement.scrollWidth - window.innerWidth)).toBeLessThanOrEqual(0);
      });
    });
  }
});

test("the header stays opaque over the content scrolling under it", async ({ page }) => {
  for (const path of ["/", "/third-party.html"]) {
    await page.goto(path);
    await page.evaluate(() => window.scrollTo(0, 900));
    const alpha = await page.locator(".topbar").evaluate((header) => {
      const color = getComputedStyle(header).backgroundColor;
      const parts = color.match(/[\d.]+/g) ?? [];
      return parts.length === 4 ? Number(parts[3]) : parts.length === 3 ? 1 : 0;
    });
    expect(alpha).toBe(1);
  }
});

test("only the current level looks selected, even under the pointer", async ({ page }) => {
  const look = (name: RegExp) =>
    page.getByRole("button", { name }).evaluate((card) => {
      const style = getComputedStyle(card);
      return { border: style.borderTopColor, background: style.backgroundColor };
    });
  await page.getByRole("button", { name: /Cross dock/ }).click();
  const current = await look(/Cross dock/);
  const idle = await look(/Pallet rack/);
  await page.getByRole("button", { name: /Turntable/ }).hover();
  const hovered = await look(/Turntable/);
  // No trace of the accent (34, 211, 238), which marks the current level.
  expect(current.border).toContain("34, 211, 238");
  expect(hovered.border).not.toContain("34, 211, 238");
  expect(hovered.background).toBe(idle.background);
  expect(hovered.background).not.toBe(current.background);
  await expect(page.locator('.level[aria-current="true"]')).toHaveCount(1);
});
