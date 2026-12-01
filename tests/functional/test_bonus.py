"""my_sokoban_bonus: the same game, lost as soon as a move makes the level impossible."""

from __future__ import annotations

from conftest import Open, run
from terminal import MAPS, printed_last

VALID = MAPS / "valid"
WALL_REASON = "Lost: This box is against a wall with no storage along it: it can never reach one.\n"
AFTER_THE_PUSH = "#######\n# X   #\n# P   #\n#    O#\n#######\n"


def test_the_subjects_binary_plays_on_after_a_hopeless_push(play: Open) -> None:
    terminal = play(VALID / "against_wall.txt")
    terminal.wait_for_text("# X   #")
    terminal.press("u")
    terminal.wait_for_text("# P   #")
    assert terminal.alive_after(1.0)
    assert terminal.board() == AFTER_THE_PUSH.rstrip("\n")


def test_the_bonus_ends_the_game_on_that_push_and_says_why(play: Open) -> None:
    terminal = play(VALID / "against_wall.txt", bonus=True)
    terminal.wait_for_text("# X   #")
    terminal.press("u")
    ended = terminal.wait_exit()
    assert ended.status == 1
    assert printed_last(ended.output, WALL_REASON + AFTER_THE_PUSH)


def test_the_bonus_still_wins_with_0(play: Open) -> None:
    terminal = play(VALID / "corridor.txt", bonus=True)
    terminal.wait_for_text("#P  X   O#")
    terminal.press("rrrrrrr")
    ended = terminal.wait_exit()
    assert ended.status == 0
    assert "Lost:" not in ended.output
    assert printed_last(ended.output, "##########\n#      PX#\n##########\n")


def test_the_bonus_names_the_subjects_loss_too(play: Open) -> None:
    terminal = play(VALID / "into_the_corner.txt", bonus=True)
    terminal.wait_for_text("# X  O#")
    terminal.press("llul")
    ended = terminal.wait_exit()
    assert ended.status == 1
    board = "#######\n#XP  O#\n#     #\n#######\n"
    assert printed_last(ended.output, "Lost: No box can move any more.\n" + board)


def test_the_bonus_ends_a_map_lost_from_the_start_at_once(play: Open) -> None:
    ended = play(VALID / "corner.txt", bonus=True).wait_exit()
    assert ended.status == 1
    board = "######\n#P X #\n#   O#\n######\n"
    assert printed_last(ended.output, WALL_REASON + board)


def test_quitting_the_bonus_gives_no_reason(play: Open) -> None:
    terminal = play(VALID / "against_wall.txt", bonus=True)
    terminal.wait_for_text("# X   #")
    terminal.press("q")
    ended = terminal.wait_exit()
    assert ended.status == 1
    assert "Lost:" not in ended.output


def as_bonus(output: bytes) -> bytes:
    """What my_sokoban prints, as my_sokoban_bonus names itself."""
    return output.replace(b"my_sokoban", b"my_sokoban_bonus")


def test_the_bonus_reads_maps_and_arguments_as_the_subjects_binary() -> None:
    usage = run("-h", bonus=True)
    assert usage.returncode == 0
    assert usage.stdout == as_bonus(run("-h").stdout)
    assert b"./my_sokoban_bonus map\n" in usage.stdout
    missing = run("no_such_map.txt", bonus=True)
    assert missing.returncode == 84
    assert missing.stderr == as_bonus(run("no_such_map.txt").stderr)
    several = run("a", "b", bonus=True)
    assert several.returncode == 84
    assert several.stderr == b"my_sokoban_bonus: one map file expected, see ./my_sokoban_bonus -h\n"
