#!/usr/bin/env python3
"""Checks the figure tables of README.md against the figures they are made of.

Usage: ci/check_readme.py SOLVED [--write]

- the table of levels: each level's name (bonus/levels/index.tsv), its boxes (the X of its
  map), and the fewest moves, pushes and positions searched that the solver of tests/solver
  reports, in SOLVED (one line per level, as make readme writes it);
- the table of positions: bonus/levels/states.tsv, which make states checks.

The exit status is 1 when a table differs, with the table it should be; --write puts it in.
"""

from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
README = ROOT / "README.md"
LEVELS = ROOT / "bonus" / "levels"

LEVELS_HEADER = "| # | Name | Boxes | Fewest moves | Pushes | Positions searched |"
STATES_HEADER = (
    "| # | Name | Positions | Unsolvable | Losing pushes | Named reason | Search "
    "| Ahead of time | Most positions one check expands |"
)


def number(value: str | int) -> str:
    """1234 as 1,234."""
    return f"{int(value):,}"


def rows(path: Path) -> list[list[str]]:
    """The tab separated lines of PATH, comments aside."""
    lines = path.read_text().splitlines()
    return [line.split("\t") for line in lines if line and not line.startswith("#")]


def names() -> dict[str, str]:
    return {row[0]: row[1] for row in rows(LEVELS / "index.tsv")}


def table(header: str, lines: list[list[str]]) -> list[str]:
    separator = "|" + " --- |" * (header.count("|") - 1)
    return [header, separator, *("| " + " | ".join(line) + " |" for line in lines)]


def levels_table(solved: Path) -> list[str]:
    """From lines like: bonus/levels/01.txt  5 moves  2 pushes  4 positions  moves."""
    titles = names()
    lines = []
    for path, moves, pushes, positions, *_ in rows(solved):
        file = Path(path).name
        boxes = (LEVELS / file).read_text().count("X")
        lines.append(
            [
                str(int(file[:2])),
                titles[file],
                str(boxes),
                number(moves.split()[0]),
                number(pushes.split()[0]),
                number(positions.split()[0]),
            ]
        )
    return table(LEVELS_HEADER, lines)


def states_table() -> list[str]:
    """file, states, unsolvable, fatal, nine reasons (search last), ahead, max nodes."""
    titles = names()
    lines = []
    for file, states, unsolvable, fatal, *reasons, ahead, most in rows(LEVELS / "states.tsv"):
        search = int(reasons[-1])
        named = int(unsolvable) - search - int(ahead)
        figures = [int(states), int(unsolvable), int(fatal), named, search, int(ahead), int(most)]
        lines.append([str(int(file[:2])), titles[file], *(number(value) for value in figures)])
    return table(STATES_HEADER, lines)


def replace(text: list[str], wanted: list[str]) -> tuple[list[str], bool]:
    """TEXT with its table that starts with the header of WANTED replaced; whether it differed."""
    start = text.index(wanted[0])
    end = start
    while end < len(text) and text[end].startswith("|"):
        end += 1
    return text[:start] + wanted + text[end:], text[start:end] != wanted


def main() -> None:
    if len(sys.argv) not in (2, 3) or sys.argv[2:] not in ([], ["--write"]):
        sys.exit("usage: check_readme.py SOLVED [--write]")
    text = README.read_text().splitlines()
    differs = []
    for wanted in (levels_table(Path(sys.argv[1])), states_table()):
        text, changed = replace(text, wanted)
        if changed:
            differs.append("\n".join(wanted))
    if sys.argv[2:] == ["--write"]:
        README.write_text("\n".join(text) + "\n")
        return
    for wanted_table in differs:
        print(f"README.md should read:\n{wanted_table}\n")
    sys.exit(1 if differs else 0)


if __name__ == "__main__":
    main()
