"""Invalid maps and unreadable files: a message on the error output, exit status 84."""

from __future__ import annotations

import os
from pathlib import Path

import pytest

from conftest import run
from terminal import MAPS, ROOT


def expected_errors() -> list[tuple[str, str]]:
    lines = (ROOT / "tests" / "fixtures" / "errors.tsv").read_text().splitlines()
    return [
        (name, message)
        for name, message in (line.split("\t") for line in lines if line and line[0] != "#")
    ]


def test_every_invalid_map_has_an_expected_message() -> None:
    listed = {name for name, _ in expected_errors()}
    assert listed == {path.name for path in (MAPS / "invalid").iterdir()}


@pytest.mark.parametrize(("name", "message"), expected_errors())
def test_an_invalid_map_is_refused(name: str, message: str) -> None:
    path = MAPS / "invalid" / name
    done = run(str(path))
    assert done.returncode == 84
    assert done.stderr.decode() == f"my_sokoban: {path}: {message}\n"
    assert done.stdout == b"", "nothing may reach the terminal before the map is valid"


def test_a_missing_file(tmp_path: Path) -> None:
    done = run(str(tmp_path / "nowhere"))
    assert done.returncode == 84
    assert done.stderr.decode() == (
        f"my_sokoban: {tmp_path / 'nowhere'}: no such file, or no permission to reach it\n"
    )


def test_a_directory(tmp_path: Path) -> None:
    done = run(str(tmp_path))
    assert done.returncode == 84
    assert done.stderr.decode() == f"my_sokoban: {tmp_path}: this is a directory, not a map file\n"


def test_a_device() -> None:
    done = run("/dev/null")
    assert done.returncode == 84
    assert done.stderr == b"my_sokoban: /dev/null: not a regular file\n"


@pytest.mark.skipif(os.geteuid() == 0, reason="root may read any file")
def test_a_file_without_read_permission(tmp_path: Path) -> None:
    locked = tmp_path / "locked"
    locked.write_text("#####\n#PXO#\n#####\n")
    locked.chmod(0)
    done = run(str(locked))
    assert done.returncode == 84
    assert done.stderr.decode() == f"my_sokoban: {locked}: the file cannot be opened for reading\n"


def test_a_file_larger_than_any_map(tmp_path: Path) -> None:
    huge = tmp_path / "huge"
    with huge.open("wb") as file:
        file.truncate(32 * 1024 * 1024 + 1)
    done = run(str(huge))
    assert done.returncode == 84
    assert done.stderr.decode() == f"my_sokoban: {huge}: the file is too large to be a map\n"


@pytest.mark.parametrize("term", [None, "no-such-terminal"])
def test_a_terminal_ncurses_cannot_drive(term: str | None) -> None:
    done = run(str(MAPS / "valid" / "one_push.txt"), term=term)
    assert done.returncode == 84
    assert done.stderr == (
        b"my_sokoban: cannot start the terminal interface: is TERM set to a known terminal?\n"
    )
