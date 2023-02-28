# 3. Checking the functions the binary imports

Status: accepted

## Context

The subject allows every function of ncurses and, from the C library, a short list. A compiler
can call functions the code never names: GCC turns copy and fill loops into `memcpy` and
`memset`, and Ubuntu's GCC turns `read` into `__read_chk` with `_FORTIFY_SOURCE`.

## Decision

- `ci/check_subject.py` runs the Makefile rules, then lists the imports of `my_sokoban` and
  finds the library that defines each one among those it links with. ncurses functions are
  authorized; C library functions only when `subject/allowed-functions.txt` lists them. No
  name is translated: a `__read_chk` would be refused, not read as `read`.
- CI runs it in `ci/env/Dockerfile`, Debian 13 pinned by digest, whose GCC adds no options of
  its own, so the recorded list is what the project's Makefile produces. `functions.json`
  records the commit, the image and the compiler; the page shows it only as verified when it
  comes from the commit the page was built from.
- The Makefile passes `-fno-tree-loop-distribute-patterns` apart from `CFLAGS`, so that a
  `CFLAGS` given on the command line cannot drop it. The file is read with `getline`, which has
  no fortified variant.
- `initscr` exits with status 1 on an unknown terminal, the status of a lost game:
  `setupterm` checks first and `newterm` starts curses (without the block `newterm` leaks
  when it fails).

## Consequences

Data the binary uses (`stdscr`, `LINES`, `COLS`, `cur_term`, `stdin`, `stdout`) is listed apart:
these are variables, not calls. Building with clang (`make CC=clang`) is not covered: clang
ignores the GCC flag and may call `memset`; the check would then fail, as it should.
