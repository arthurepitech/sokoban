# 2. The same C game in the browser

Status: accepted

## Context

The page must play the C game: its map reader, rules, end of game and drawing, not a
JavaScript copy. ncurses does not exist in a browser, and its blocking `getch` loop cannot run
on a page without Asyncify.

## Decision

- The loop is split: `play_key` (src/play.c) does what one key does and draws the screen. The
  terminal calls it in a `getch` loop (src/terminal.c); the page calls it once per key through
  `web/platform/api.c`.
- `web/platform/curses.h` and `curses.c` stand in for the five curses calls the game draws
  with (`erase`, `move`, `mvaddch`, `mvaddnstr`, `refresh`) and for `LINES` and `COLS`, with
  the key codes of ncurses. They keep a grid of characters in memory; `refresh` copies it to
  the grid the page reads. The page gives the size of its board in lines and columns, as a
  terminal reports a resize, and the C code decides whether the map fits.
- The page only reads: the characters and the bold attribute of each cell, the tile under a
  cell (to draw the floor), and the counters.

## Consequences

The C files compiled for the page are those of the binary, minus the file reading and the
terminal loop. The unit tests draw with the same in-memory curses, so what the screen shows is
tested cell by cell; the real ncurses is tested by the functional tests in a pseudo-terminal.
