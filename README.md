# my_sokoban

The warehouse game of the Epitech first year (B-PSU-100), in C with ncurses: push every box
`X` onto a storage location `O`, one square at a time, never pulling. It runs in a terminal,
and the same C code, compiled to WebAssembly, runs the page where it can be played:
[sokoban.adsdevelopment.site](https://sokoban.adsdevelopment.site).

```bash
make
./my_sokoban bonus/levels/03.txt
./my_sokoban -h
make bonus
./my_sokoban_bonus bonus/levels/14.txt
```

The arrow keys move, the space bar resets, `q` leaves. The exit status is 0 when every box is
on storage, 1 when no box can move any more (or after `q`), 84 on an error, with a message on
the error output. `my_sokoban_bonus` plays the same game, and also ends it with status 1 as
soon as a move makes the level impossible: it prints why, then the last turn. The page runs
this bonus build.

## The subject's rules, and how they are checked

The subject is public in
[Studio-17/Epitech-Subjects](https://github.com/Studio-17/Epitech-Subjects/blob/main/Semester-1/B-PSU-100/My_sokoban/My_sokoban/B-PSU-100_my_sokoban.pdf).

| Rule | Where | Checked by |
| --- | --- | --- |
| Binary `my_sokoban`, C, a Makefile with `re`, `clean` and `fclean` | `Makefile` | `ci/check_subject.py` runs each rule and checks what it leaves |
| Every ncurses function, and from the C library only malloc, free, exit, (f)open, (f)close, (f)read, (f)write, getline, ioctl, usleep, sigaction, signal, stat, lstat, fstat | `subject/allowed-functions.txt` | `ci/check_subject.py`: `nm -u` of the binary built by the Makefile in a pinned Debian 13 image, each name matched with the library that defines it |
| A valid map holds only SPACE, `\n`, `#`, `X`, `O`, `P`; otherwise exit with an error | `src/map.c` | unit tests, and `tests/fixtures/errors.tsv` for the binary and the WebAssembly build |
| Error messages on the error output, exit status 84 | `src/errors.c`, `src/program.c` | functional tests |
| Every box on storage: 0; no box can move any more: 1; print the last turn | `src/game.c`, `src/game_push.c`, `src/last_turn.c` | unit and functional tests |
| Space resets, arrow keys play | `src/play.c` | unit and functional tests |
| A terminal too small for the map shows a centred message asking to enlarge it | `src/screen_message.c` | unit tests cell by cell, functional tests with resizes |
| `-h` prints the usage of the subject | `src/program.c` | functional tests |
| Bonuses in `bonus/` | undo (`bonus/undo.c`), the levels (`bonus/levels/`), and `my_sokoban_bonus` (`make bonus`), which ends a game as soon as it is proven lost | unit, functional, exhaustive and web tests |

What the subject leaves open, decided in [docs/adr](docs/adr):

- **No box can move any more**: a box can move when the player can walk, without pushing
  anything, to the square on one side of it while the square on the other side is free. When
  none can, nothing the player does can change the warehouse: exit status 1. Boxes already on
  storage count like the others.
- More storage locations than boxes is allowed; more boxes than storage locations is refused,
  since such a map could never be solved. A map needs one player and at least one box.
- Squares past the edge or past the end of a short line block like walls, so an open map
  cannot crash the game.
- `q` leaves without solving: status 1. The last turn is printed on the standard output once
  the terminal is given back, so that it stays visible after the alternate screen closes.

The binary imports <!-- figure:functions -->24<!-- /figure --> functions: from the C library `fopen`, `getline`, `fclose`, `stat`,
`malloc`, `free`, `write` and `usleep`, the rest from ncurses. GCC is told not to turn plain
loops into `memset` or `memcpy` calls (`-fno-tree-loop-distribute-patterns`, kept apart from
`CFLAGS`), and the check runs in Debian, whose GCC adds no `_FORTIFY_SOURCE` of its own.

## Tests

| Command | What runs |
| --- | --- |
| `make unit` | <!-- figure:criterion -->122<!-- /figure --> Criterion tests: map, rules, the loss on <!-- figure:random-maps -->3,000<!-- /figure --> random maps against trying every move, screen and keys (drawn with the in-memory curses of the page), the loader, failed allocations (`-Wl,--wrap=malloc`) in the program as in the game, undo, the page's entry points, every level solved by its solution and by a solver; for the bonus analysis, each way of losing next to a look-alike that is not lost, every verdict on <!-- figure:random-maps-analysis -->5,000<!-- /figure --> random maps against a complete solver, no move of a shipped solution judged lost, and a trap per level lost on its very push |
| `make functional` | <!-- figure:pytest -->62<!-- /figure --> pytest cases: the real binaries in a pseudo-terminal (pexpect, with pyte as the terminal), arrows, space, resizes, errors, exit statuses, every level typed in, and the bonus ending a game on a hopeless push with its reason |
| `make sanitize` | both again, built with AddressSanitizer and UBSan |
| `make memcheck` | both again under valgrind: any error or lost block fails |
| `make coverage` | lines and branches of both together: <!-- figure:coverage-lines -->99%<!-- /figure --> of lines, <!-- figure:coverage-branches -->96%<!-- /figure --> of branches |
| `make lint` | ruff and mypy `--strict` on the Python |
| `make check` | the subject's rules on both binaries, written to `functions.json` |
| `make levels` | the fewest moves of each level |
| `make states` | every position of every level judged by the analysis against the exact answer (also in WebAssembly: `make -C web states`) |
| `make readme` | the figure tables of this README, against what the solver reports and `bonus/levels/states.tsv` |
| `make figures` | what the C suites count, and their coverage, in `c-figures.json`: `npm run figures` in `web/` then checks every figure of the page, the READMEs and the ADRs against it, the other suites and the repository |

They need gcc, make, the ncurses headers, Criterion, valgrind and
[uv](https://docs.astral.sh/uv/); `sh ci/docker.sh 'make tests_run'` runs them in the CI image
instead. CI also builds the page, runs its Vitest and Playwright suites (`web/`), checks the
workflows with actionlint and zizmor, scans the history with gitleaks, and on `main`
publishes the site as a signed image (`ghcr.io/arthurepitech/my-sokoban-web`), scanned by
Trivy, with provenance and SBOM attestations.

## Levels

<!-- figure:levels -->14<!-- /figure --> levels designed for this project, none taken from the original game or a published
collection. `bonus/levels/index.tsv` gives each its solution; a test replays it through
`game_move` and runs the solver of `tests/solver/` (Dijkstra over the positions after each
push, with dead squares and frozen 2x2 blocks pruned, both sound), which finds none shorter.

| # | Name | Boxes | Fewest moves | Pushes | Positions searched |
| --- | --- | --- | --- | --- | --- |
| 1 | First crate | 1 | 5 | 2 | 4 |
| 2 | Side by side | 2 | 10 | 6 | 97 |
| 3 | Back room | 2 | 25 | 13 | 286 |
| 4 | Corner shop | 2 | 27 | 9 | 108 |
| 5 | Pallet rack | 3 | 31 | 14 | 695 |
| 6 | Turntable | 3 | 33 | 7 | 293 |
| 7 | Freight lift | 3 | 31 | 8 | 56 |
| 8 | Loading dock | 3 | 37 | 9 | 3,304 |
| 9 | Narrow aisle | 3 | 32 | 14 | 799 |
| 10 | Cold storage | 4 | 31 | 12 | 5,120 |
| 11 | Inventory | 4 | 51 | 16 | 2,120 |
| 12 | Zigzag | 3 | 61 | 24 | 1,646 |
| 13 | Cross dock | 4 | 44 | 12 | 94,490 |
| 14 | Night shift | 4 | 94 | 27 | 45,207 |

## Losing as soon as it is proven (bonus)

The subject's rule ends a game once no box can move, and `my_sokoban` keeps it as it is. A
level is often lost long before: a box pushed against a wall with no storage along it can
still slide, but it will never reach a storage location. `my_sokoban_bonus` and the page judge
every move ([ADR 4](docs/adr/0004-losing-as-soon-as-it-is-proven.md)) and end the game only on
a proof, saying which boxes and squares it is about:

| Reason | Proof |
| --- | --- |
| No box can move | the subject's rule |
| A corner, a wall without storage, another dead square | no push can ever bring the box to a storage location (a pull search from every storage location, once per map) |
| Frozen boxes | walls and other frozen boxes hold them on both axes, checked recursively, 2x2 blocks included |
| Too few storage locations for a group | no one to one matching between those boxes and the storage locations they can reach |
| A corral, a closed diagonal | an area the player cannot enter, whose fencing boxes alone cannot be stored |
| Exhaustive search | every position reachable by pushes was tried, none is solved |

One check expands at most <!-- figure:budget -->1,000<!-- /figure --> positions, corrals and search together: a budget of
positions, not of time, since the subject authorizes no clock, and a count gives the same
verdict everywhere. When neither a detector nor the search settles a position, the game goes
on.

Every position each level can reach is checked by `make states`
([tests/solver/states.c](tests/solver/states.c)): the positions reachable by pushes, worked
out exactly as solvable or not, then the verdict of the analysis on each, as after the move
that reaches it. No solvable position is ever declared lost, and every unsolvable one is lost
on that very move: by a named reason, by the search within the budget of one check, or, for
the few that would need more, from `bonus/settled.c`, positions settled ahead of time by the
same exhaustive search and shipped with the levels. The figures are kept in
`bonus/levels/states.tsv`, and `make readme` checks that the tables of this file match them
and what the solver reports:

| # | Name | Positions | Unsolvable | Losing pushes | Named reason | Search | Ahead of time | Most positions one check expands |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | First crate | 18 | 10 | 8 | 10 | 0 | 0 | 4 |
| 2 | Side by side | 378 | 333 | 112 | 333 | 0 | 0 | 9 |
| 3 | Back room | 771 | 633 | 238 | 633 | 0 | 0 | 47 |
| 4 | Corner shop | 122 | 64 | 67 | 64 | 0 | 0 | 14 |
| 5 | Pallet rack | 6,500 | 5,891 | 962 | 5,890 | 1 | 0 | 26 |
| 6 | Turntable | 1,233 | 1,057 | 371 | 1,049 | 8 | 0 | 81 |
| 7 | Freight lift | 771 | 747 | 37 | 747 | 0 | 0 | 13 |
| 8 | Loading dock | 7,678 | 6,698 | 1,165 | 6,697 | 1 | 0 | 35 |
| 9 | Narrow aisle | 1,332 | 1,113 | 364 | 1,106 | 7 | 0 | 29 |
| 10 | Cold storage | 15,057 | 14,201 | 2,566 | 14,199 | 2 | 0 | 70 |
| 11 | Inventory | 28,964 | 28,162 | 1,162 | 28,128 | 34 | 0 | 54 |
| 12 | Zigzag | 3,308 | 2,957 | 574 | 2,886 | 71 | 0 | 397 |
| 13 | Cross dock | 100,244 | 86,363 | 24,760 | 86,109 | 80 | 174 | 996 |
| 14 | Night shift | 101,720 | 94,490 | 12,583 | 93,732 | 758 | 0 | 1,000 |

## The web page

`web/` compiles the same C (minus the file reading and the terminal loop) with Emscripten
7.0.1. ncurses does not exist in a browser: `web/platform/curses.c` stands in for the five
calls the game draws with, on a grid of characters in memory, and `web/platform/api.c` sends
each key to the same `play_key` as the terminal. The page draws the grid, keeps levels and
best scores in the browser, and decides no rule. See [web/README.md](web/README.md) and
[THIRD-PARTY.md](THIRD-PARTY.md).

## Layout

| Folder | Content |
| --- | --- |
| `src/`, `include/` | The game: map, rules, screen, keys, the ncurses front end |
| `bonus/` | Undo, the analysis of `my_sokoban_bonus`, and the levels with their solutions |
| `tests/unit/`, `tests/solver/` | Criterion tests, the solver they use, and the walk over every position of a level |
| `tests/functional/`, `tests/fixtures/` | The pseudo-terminal tests (uv project), the maps they read |
| `subject/`, `ci/` | What the subject allows, the check, the CI image |
| `web/` | The page: the C build for WebAssembly, the curses of the page, TypeScript, tests |
| `docs/adr/` | The decisions the subject leaves open |

## About

Epitech project (first year, 2023), written alone.
