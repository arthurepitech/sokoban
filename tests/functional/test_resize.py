"""A terminal too small for the map: a centred message until it is large enough again."""

from __future__ import annotations

from conftest import Open
from terminal import MAPS, Terminal

WIDE = MAPS / "valid" / "wide.txt"


def assert_centred(terminal: Terminal) -> None:
    lines = terminal.lines()
    used = [index for index, line in enumerate(lines) if line]
    assert used, "the screen is empty"
    top, bottom = used[0], used[-1]
    assert top == (len(lines) - (bottom - top + 1)) // 2
    width = terminal.screen.columns
    for line in lines[top : bottom + 1]:
        text = line.strip()
        assert line.startswith(" " * ((width - len(text)) // 2) + text[:1])


def test_a_terminal_too_small_from_the_start(play: Open) -> None:
    terminal = play(WIDE, rows=6, cols=20)
    terminal.wait_for_text("columns and 3 lines.")
    assert terminal.lines() == [
        " Please enlarge the",
        "terminal to see the",
        "     whole map.",
        "  The map needs 30",
        "columns and 3 lines.",
        "",
    ]
    assert_centred(terminal)


def test_the_message_comes_and_goes_with_the_size(play: Open) -> None:
    terminal = play(WIDE)
    terminal.wait_for_text("#P  X")
    terminal.resize(12, 29)
    terminal.wait_for_text("3 lines.")
    assert "#" not in terminal.text()
    assert_centred(terminal)
    terminal.resize(12, 30)
    terminal.wait_for_text("#P  X")
    assert "enlarge" not in terminal.text()
    assert terminal.lines()[4] == "#" * 30
    assert terminal.lines()[5].startswith("#P  X")
    terminal.resize(2, 80)
    terminal.wait_for_text("The map needs 30 columns and 3 lines.")
    assert terminal.lines()[1].strip() == "The map needs 30 columns and 3 lines."


def test_keys_wait_while_the_map_is_hidden(play: Open) -> None:
    terminal = play(WIDE)
    terminal.wait_for_text("#P  X")
    terminal.resize(10, 20)
    terminal.wait_for_text("Please enlarge")
    terminal.press("rrr ")
    terminal.settle()
    terminal.resize(24, 80)
    terminal.wait_for_text("#P  X")
