"""Playing in a terminal: moves, pushes, reset, the win, the loss, the last turn."""

from __future__ import annotations

import time

import pytest

from conftest import Open
from terminal import MAPS, ROOT, printed_last

VALID = MAPS / "valid"


def test_the_map_is_drawn_in_the_middle(play: Open) -> None:
    terminal = play(VALID / "one_push.txt")
    terminal.wait_for_text("#PXO#")
    lines = terminal.lines()
    assert lines[10] == " " * 37 + "#####"
    assert lines[11] == " " * 37 + "#PXO#"
    assert lines[12] == " " * 37 + "#####"
    assert [line for line in lines if line] == lines[10:13]


def test_arrows_walk_and_push(play: Open) -> None:
    terminal = play(VALID / "two_boxes.txt")
    terminal.wait_for_text("#P XO #")
    terminal.press("r")
    terminal.wait_for_text("# PXO #")
    terminal.press("r")
    terminal.wait_for_text("#  PX #")
    terminal.press("l")
    terminal.wait_for_text("# P X #")
    terminal.press("d")
    terminal.settle()
    assert terminal.board() == "#######\n# P X #\n# X  O#\n#######"


def test_storage_shows_again_when_left(play: Open) -> None:
    terminal = play(VALID / "stored_box_moves.txt")
    terminal.wait_for_text("#  P  #")
    terminal.press("rdd")
    terminal.wait_for_text("#   P #")
    assert "#  XO #" in terminal.text()
    terminal.press("u")
    terminal.wait_for_text("#   O #")
    assert "#  XP #" in terminal.text()


def test_space_resets_the_game(play: Open) -> None:
    terminal = play(VALID / "two_boxes.txt")
    terminal.wait_for_text("#P XO #")
    terminal.press("rr")
    terminal.wait_for_text("#  PX #")
    terminal.press(" ")
    terminal.wait_for_text("#P XO #")
    assert "# X  O#" in terminal.text()


def test_typed_letters_do_not_reach_the_board(play: Open) -> None:
    terminal = play(VALID / "one_push.txt")
    terminal.wait_for_text("#PXO#")
    terminal.press("abc\n\t")
    terminal.settle()
    assert terminal.board() == "#####\n#PXO#\n#####"


def test_waiting_for_a_key_takes_no_cpu(play: Open) -> None:
    terminal = play(VALID / "one_push.txt")
    terminal.wait_for_text("#PXO#")
    terminal.settle()
    before = terminal.cpu_seconds()
    time.sleep(1.5)
    assert terminal.cpu_seconds() - before < 0.1


def test_a_win_exits_with_0_after_showing_the_last_turn(play: Open) -> None:
    terminal = play(VALID / "corridor.txt")
    terminal.wait_for_text("#P  X   O#")
    terminal.press("rrrrrrr")
    terminal.wait_for_text("#      PX#")
    ended = terminal.wait_exit()
    assert ended.status == 0
    assert printed_last(ended.output, "##########\n#      PX#\n##########\n")


def test_no_box_can_move_exits_with_1(play: Open) -> None:
    terminal = play(VALID / "corner.txt")
    terminal.wait_for_text("#P X #")
    terminal.press("rr")
    terminal.wait_for_text("#  PX#")
    ended = terminal.wait_exit()
    assert ended.status == 1
    assert printed_last(ended.output, "######\n#  PX#\n#   O#\n######\n")


def test_a_map_lost_from_the_start_ends_at_once(play: Open) -> None:
    ended = play(VALID / "stuck_at_start.txt").wait_exit()
    assert ended.status == 1
    # The walls of the last line that touch no square the player reaches are not drawn.
    assert printed_last(ended.output, "#####\n#PO #\n##X##\n ###\n")


def test_a_messy_map_is_drawn_clean_in_the_middle(play: Open) -> None:
    terminal = play(VALID / "messy.txt", rows=9, cols=21)
    terminal.wait_for_text("#P  ####")
    assert terminal.lines() == [
        "",
        "",
        "      #####",
        "      #P  ####",
        "      # X  O #",
        "      ########",
        "",
        "",
        "",
    ]
    terminal.press("q")
    ended = terminal.wait_exit()
    assert printed_last(ended.output, "#####\n#P  ####\n# X  O #\n########\n")


def test_a_box_on_storage_that_can_move_keeps_the_game_going(play: Open) -> None:
    terminal = play(VALID / "stored_box_moves.txt")
    terminal.wait_for_text("#  P  #")
    terminal.press("ldr")
    terminal.wait_for_text("#  PX #")
    terminal.settle(1.0)
    assert terminal.child.isalive()


def test_q_leaves_unsolved_with_1(play: Open) -> None:
    terminal = play(VALID / "ragged.txt")
    terminal.wait_for_text("#PX O#")
    terminal.press("q")
    ended = terminal.wait_exit()
    assert ended.status == 1
    assert printed_last(ended.output, "#####\n#PX O#\n#  ###\n####\n")


def levels() -> list[tuple[str, str, str]]:
    lines = (ROOT / "bonus" / "levels" / "index.tsv").read_text().splitlines()
    rows = [line.split("\t") for line in lines if line and not line.startswith("#")]
    return [(file, name, solution) for file, name, solution in rows]


@pytest.mark.parametrize(("file", "name", "solution"), levels(), ids=[row[1] for row in levels()])
def test_each_level_is_solved_by_its_solution(
    play: Open, file: str, name: str, solution: str
) -> None:
    terminal = play(ROOT / "bonus" / "levels" / file)
    terminal.wait_for_text("P")
    terminal.press(solution)
    ended = terminal.wait_exit()
    assert ended.status == 0, f"{name} not solved"
