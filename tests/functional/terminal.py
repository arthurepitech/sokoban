"""Runs my_sokoban in a pseudo-terminal, as a player would, and reads what the screen shows.

pexpect gives the program a real terminal (ncurses needs one); pyte plays the part of the
terminal emulator, so the tests read lines of characters rather than escape sequences.
"""

from __future__ import annotations

import os
import shlex
import textwrap
import time
from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path

import pexpect
import pyte

ROOT = Path(__file__).resolve().parents[2]
MAPS = ROOT / "tests" / "fixtures" / "maps"

# The keys ncurses expects from a terminal whose type is "screen", in keypad mode.
UP = "\x1bOA"
DOWN = "\x1bOB"
RIGHT = "\x1bOC"
LEFT = "\x1bOD"
KEYS = {"u": UP, "d": DOWN, "l": LEFT, "r": RIGHT}

# "screen" has no "repeat character" capability, which pyte does not emulate.
TERM = "screen"


def binary(bonus: bool = False) -> list[str]:
    """The command that starts my_sokoban, or its bonus: the tested build, maybe under valgrind."""
    wrapper = shlex.split(os.environ.get("SOKOBAN_WRAPPER", ""))
    if bonus:
        path = os.environ.get("SOKOBAN_BONUS_BINARY", str(ROOT / "my_sokoban_bonus"))
    else:
        path = os.environ.get("SOKOBAN_BINARY", str(ROOT / "my_sokoban"))
    return [*wrapper, str(Path(path).resolve())]


def patience() -> float:
    """Seconds to wait for the screen: valgrind makes everything slower."""
    return 60.0 if os.environ.get("SOKOBAN_WRAPPER") else 10.0


def quiet_time() -> float:
    """How long the program must write nothing to count as waiting for a key."""
    return 1.0 if os.environ.get("SOKOBAN_WRAPPER") else 0.15


@dataclass
class Ended:
    status: int | None
    output: str


class Terminal:
    def __init__(
        self, map_path: Path | str, rows: int = 24, cols: int = 80, bonus: bool = False
    ) -> None:
        self.screen = pyte.Screen(cols, rows)
        self.stream = pyte.ByteStream(self.screen)
        self.raw = bytearray()
        command = binary(bonus)
        env = {**os.environ, "TERM": TERM}
        self.child: pexpect.spawn[bytes] = pexpect.spawn(
            command[0], [*command[1:], str(map_path)], dimensions=(rows, cols), env=env
        )

    def _read(self, timeout: float) -> bool:
        """Feeds what the program wrote to the screen; False once it has exited."""
        try:
            data = self.child.read_nonblocking(65536, timeout=timeout)
        except pexpect.TIMEOUT:
            return True
        except pexpect.EOF:
            return False
        self.raw.extend(data)
        self.stream.feed(data)
        return True

    def lines(self) -> list[str]:
        return [line.rstrip() for line in self.screen.display]

    def text(self) -> str:
        return "\n".join(line for line in self.lines() if line)

    def board(self) -> str:
        """The lines in use, without the margin that centres them."""
        return textwrap.dedent(self.text())

    def wait_for(self, seen: Callable[[Terminal], bool], what: str) -> None:
        """Waits until SEEN holds, then until the program is done drawing."""
        deadline = time.monotonic() + patience()
        while not seen(self):
            if time.monotonic() > deadline:
                raise AssertionError(f"timed out waiting for {what}; the screen:\n{self.text()}")
            if not self._read(0.05) and not seen(self):
                raise AssertionError(f"exited before {what}; the screen:\n{self.text()}")
        self.settle()

    def wait_for_text(self, text: str) -> None:
        self.wait_for(lambda terminal: text in terminal.text(), repr(text))

    def settle(self, quiet: float | None = None) -> None:
        """Reads until the program has written nothing for QUIET seconds."""
        quiet = quiet_time() if quiet is None else quiet
        before = -1
        while self.child.isalive() and len(self.raw) != before:
            before = len(self.raw)
            self._read(quiet)

    def press(self, keys: str) -> None:
        """Sends keys written u d l r (arrows), or any other character as it is."""
        self.child.send("".join(KEYS.get(key.lower(), key) for key in keys))

    def resize(self, rows: int, cols: int) -> None:
        self.screen.resize(rows, cols)
        self.child.setwinsize(rows, cols)

    def cpu_seconds(self) -> float:
        """User and system time the program used so far, from /proc."""
        fields = Path(f"/proc/{self.child.pid}/stat").read_text().rsplit(")", 1)[1].split()
        return (int(fields[11]) + int(fields[12])) / os.sysconf("SC_CLK_TCK")

    def alive_after(self, seconds: float) -> bool:
        """Whether the program still runs SECONDS later, waiting for a key."""
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            if not self._read(0.05):
                return False
        return self.child.isalive()

    def wait_exit(self) -> Ended:
        deadline = time.monotonic() + patience()
        while self._read(0.1):
            if time.monotonic() > deadline:
                raise AssertionError(f"still running; the screen:\n{self.text()}")
        self.child.close()
        return Ended(self.child.exitstatus, self.raw.decode("latin-1"))

    def close(self) -> None:
        if self.child.isalive():
            self.child.terminate(force=True)
        self.child.close()


def printed_last(output: str, board: str) -> bool:
    """Whether the output ends with BOARD, printed once the terminal is given back."""
    return output.endswith(board.replace("\n", "\r\n"))
