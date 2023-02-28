# Web page

my_sokoban_bonus, the bonus build of my_sokoban, compiled to WebAssembly and played in the
page. Live at
[sokoban.adsdevelopment.site](https://sokoban.adsdevelopment.site).

```bash
make build   # Emscripten (in Docker), the levels, npm install, then vite build into dist/
make test    # typecheck, Vitest (unit, and the WebAssembly build), Playwright
npm run figures  # every figure of the page and the READMEs, once src/generated holds c-figures.json
make states  # every position of every level judged in WebAssembly, within the time of a check
npm run dev  # local server with hot reload, once make wasm levels has run
```

| Folder | Content |
| --- | --- |
| `platform/` | The C the page adds: `curses.c`, a curses on a grid of characters in memory (erase, move, mvaddch, mvaddnstr, refresh, LINES, COLS, the ncurses key codes), and `api.c`, which sends each key to `play_key`, runs the analysis of `bonus/` after each move, and reads back the counters, the verdict, its reason and the squares it marks |
| `scripts/` | `build-levels.mjs` (the levels of `bonus/levels` as `src/generated/levels.json`), `third-party.ts` (the Vite plugin that lists what the bundle ships, with each licence), `sbom.ts` (the CycloneDX 1.6 SBOM of the release, from that list) |
| `src/core/` | The engine around the WebAssembly module, the zoom and the board size, swipes, progress in `localStorage`, what a screen reader hears |
| `src/ui/` | The board, the game view, the levels, the map loader, the subject check; DOM built with `textContent` only |
| `src/subject/` | Reads the `functions.json` CI recorded, and decides what the page may claim |
| `third-party/` | The parts of Emscripten compiled into `sokoban.wasm`, with their licence texts |
| `tests/` | `unit/`, `integration/` (the WebAssembly build: every invalid map gives the binary's message, every level is solved by its solution), `e2e/` (Playwright on a desktop, a Pixel 7 and an iPhone 15, under the production CSP) |

The page is a terminal: its board holds LINES x COLS square cells of the zoom's size, and the C
code decides from those two numbers whether the map fits. A level opens at the largest zoom
that shows it whole; zooming in past that shows the message of the C code, as a small terminal
does. Keys are refused once the game is over, as the binary would have exited; the page then
shows the exit status it would have returned, and offers undo and restart. A game the analysis
proves lost ends there: the page marks the boxes and squares the reason is about, and says it
in words, to the screen reader as well.
