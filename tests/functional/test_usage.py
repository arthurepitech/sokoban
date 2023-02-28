"""The command line: -h, and the wrong number of arguments."""

from __future__ import annotations

import pytest

from conftest import run

# The subject's USAGE and DESCRIPTION, with ASCII quotes.
USAGE = (
    "USAGE\n"
    "     ./my_sokoban map\n"
    "DESCRIPTION\n"
    "     map  file representing the warehouse map, containing '#' for walls,\n"
    "          'P' for the player, 'X' for boxes and 'O' for storage locations.\n"
)
EXPECTED_ONE = b"my_sokoban: one map file expected, see ./my_sokoban -h\n"


def test_h_prints_the_usage_of_the_subject() -> None:
    done = run("-h")
    assert done.returncode == 0
    assert done.stdout.decode() == USAGE
    assert done.stderr == b""


@pytest.mark.parametrize("args", [(), ("a", "b"), ("-h", "map")])
def test_anything_but_one_map_is_an_error(args: tuple[str, ...]) -> None:
    done = run(*args)
    assert done.returncode == 84
    assert done.stdout == b""
    assert done.stderr == EXPECTED_ONE
