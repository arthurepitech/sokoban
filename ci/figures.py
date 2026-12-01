#!/usr/bin/env python3
"""Writes what the C suites count, for the figures of the page and the READMEs.

Usage: ci/figures.py UNIT_TESTS COVERAGE_SUMMARY OUTPUT.json

- the Criterion tests UNIT_TESTS lists (--list);
- the pytest cases of tests/functional, parametrized ones included (--collect-only);
- the line and branch coverage of COVERAGE_SUMMARY, the JSON summary of make coverage.

CI runs it after make coverage (make figures) and hands OUTPUT to the job that builds the
page, where web/scripts/figures.ts checks every figure against it.
"""

from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PYTEST = ["uv", "run", "--project", "tests/functional", "--locked", "pytest"]


def run(command: list[str]) -> str:
    return subprocess.run(command, cwd=ROOT, capture_output=True, text=True, check=True).stdout


def criterion(binary: str) -> int:
    """Criterion's listing gives each suite as 'name: N tests'."""
    found = re.findall(r"^\S+: (\d+) tests?$", run([binary, "--list"]), re.MULTILINE)
    return sum(int(count) for count in found)


def pytest() -> int:
    summary = run([*PYTEST, "--collect-only", "-q", "tests/functional"]).strip().splitlines()[-1]
    match = re.match(r"(\d+) tests? collected", summary)
    if match is None:
        sys.exit(f"figures.py: no count in the pytest summary: {summary}")
    return int(match.group(1))


def main() -> None:
    if len(sys.argv) != 4:
        sys.exit("usage: figures.py UNIT_TESTS COVERAGE_SUMMARY OUTPUT.json")
    coverage = json.loads(Path(sys.argv[2]).read_text())
    figures = {
        "criterion": criterion(sys.argv[1]),
        "pytest": pytest(),
        "lines": coverage["line_percent"],
        "branches": coverage["branch_percent"],
    }
    Path(sys.argv[3]).write_text(json.dumps(figures, indent=2) + "\n")
    print(f"{sys.argv[3]}: {figures}")


if __name__ == "__main__":
    main()
