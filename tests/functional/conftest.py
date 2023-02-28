"""Fixtures: a pseudo-terminal per test, closed afterwards, and plain runs without one."""

from __future__ import annotations

import os
import subprocess
from collections.abc import Callable, Iterator
from pathlib import Path

import pytest

from terminal import TERM, Terminal, binary

Open = Callable[..., Terminal]


@pytest.fixture
def play() -> Iterator[Open]:
    opened: list[Terminal] = []

    def start(
        map_path: Path | str, rows: int = 24, cols: int = 80, bonus: bool = False
    ) -> Terminal:
        terminal = Terminal(map_path, rows, cols, bonus)
        opened.append(terminal)
        return terminal

    yield start
    for terminal in opened:
        terminal.close()


def run(
    *args: str, term: str | None = TERM, bonus: bool = False
) -> subprocess.CompletedProcess[bytes]:
    """Runs my_sokoban, or its bonus, without a terminal: for what precedes the game."""
    env = {key: value for key, value in os.environ.items() if key != "TERM"}
    if term is not None:
        env["TERM"] = term
    return subprocess.run(
        [*binary(bonus), *args], capture_output=True, env=env, stdin=subprocess.DEVNULL, timeout=120
    )
