#!/usr/bin/env python3
"""Checks the delivered binary against the subject's rules and writes functions.json.

Usage: ci/check_subject.py OUTPUT.json

- runs the Makefile rules the subject asks for (all, clean, fclean, re) and checks what
  each leaves: my_sokoban and its objects, or nothing;
- builds the bonus, my_sokoban_bonus, with make bonus;
- lists what each binary imports (nm -u) and finds the library that defines each symbol
  among those it links with (readelf -d): every function of ncurses is authorized, and
  from the C library only those of subject/allowed-functions.txt. Variables (stdscr, LINES,
  stdin...) are listed apart, and so are the symbols of the compiler and of the C start-up
  code. No name is translated: a __read_chk would be reported as it is, and refused.

CI runs it in the image of ci/env/Dockerfile (ci/docker.sh), on x86-64 Linux, and the JSON
records that image. The exit status is 1 on any violation, so CI fails.
"""

from __future__ import annotations

import json
import os
import platform
import re
import subprocess
import sys
from pathlib import Path
from typing import TypedDict

ROOT = Path(__file__).resolve().parent.parent
BINARY = "my_sokoban"
BONUS = "my_sokoban_bonus"
STARTUP = {
    "__libc_start_main",
    "__gmon_start__",
    "__cxa_finalize",
    "__stack_chk_fail",
    "_ITM_deregisterTMCloneTable",
    "_ITM_registerTMCloneTable",
}
C_LIBRARY = "libc.so.6"
FUNCTION_TYPES = {"T", "W", "i"}


class Allowed(TypedDict):
    libraries: list[str]
    functions: list[str]


class Symbol(TypedDict):
    name: str
    library: str
    authorized: bool


def run(command: list[str]) -> str:
    return subprocess.run(command, cwd=ROOT, capture_output=True, text=True, check=True).stdout


def read_allowed() -> Allowed:
    allowed: Allowed = {"libraries": [], "functions": []}
    for line in (ROOT / "subject" / "allowed-functions.txt").read_text().splitlines():
        words = line.split()
        if not words or words[0].startswith("#"):
            continue
        if words[0] == "library":
            allowed["libraries"].append(words[1])
        else:
            allowed["functions"].append(words[0])
    return allowed


def make(rule: str) -> tuple[bool, bool, bool]:
    """Runs one rule: did it succeed, and are the binary and objects there after it?"""
    done = subprocess.run(["make", rule], cwd=ROOT, capture_output=True, check=False)
    objects = any((ROOT / "src").glob("*.o")) or any((ROOT / "bonus").glob("*.o"))
    return done.returncode == 0, (ROOT / BINARY).is_file(), objects


def check_makefile() -> dict[str, bool]:
    fclean = make("fclean") == (True, False, False)
    rules = {"all": make("all") == (True, True, True)}
    rules["clean"] = make("clean") == (True, True, False)
    rules["fclean"] = fclean and make("fclean") == (True, False, False)
    rules["re"] = make("re") == (True, True, True)
    rules["bonus"] = make("bonus")[0] and (ROOT / BONUS).is_file()
    return rules


def needed(binary: Path) -> list[str]:
    return re.findall(
        r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]", run(["readelf", "-d", str(binary)])
    )


def library_paths(binary: Path) -> dict[str, str]:
    """Where the loader finds each library, from ldd: name => path."""
    paths = {}
    for line in run(["ldd", str(binary)]).splitlines():
        match = re.match(r"\s*(\S+) => (\S+)", line)
        if match:
            paths[match.group(1)] = match.group(2)
    return paths


def definitions(path: str) -> dict[str, str]:
    """The symbols a library defines, name@version => nm type letter."""
    found = {}
    output = run(["nm", "-D", "--defined-only", "--with-symbol-versions", path])
    for line in output.splitlines():
        parts = line.split()
        if len(parts) == 3:
            found[parts[2].replace("@@", "@")] = parts[1]
    return found


def imported(binary: Path) -> list[str]:
    """Undefined symbols, then the variables copied into the binary (copy relocations)."""
    names = [
        line.split()[-1]
        for line in run(["nm", "-u", "--with-symbol-versions", str(binary)]).splitlines()
    ]
    for line in run(["nm", "--defined-only", "--with-symbol-versions", str(binary)]).splitlines():
        parts = line.split()
        if len(parts) == 3 and "@" in parts[2] and parts[1] in {"B", "D", "V"}:
            names.append(parts[2])
    return sorted(set(names))


def classify(binary: Path, allowed: Allowed) -> tuple[list[Symbol], list[Symbol], list[str]]:
    paths = library_paths(binary)
    tables = {name: definitions(paths[name]) for name in needed(binary) if name in paths}
    functions: list[Symbol] = []
    variables: list[Symbol] = []
    startup: list[str] = []
    for symbol in imported(binary):
        name = symbol.split("@")[0]
        if name in STARTUP:
            startup.append(name)
            continue
        library, kind = next(
            ((lib, table[symbol]) for lib, table in tables.items() if symbol in table),
            ("", "?"),
        )
        authorized = library in allowed["libraries"] or (
            library == C_LIBRARY and name in allowed["functions"]
        )
        entry: Symbol = {"name": name, "library": library, "authorized": authorized}
        (functions if kind in FUNCTION_TYPES else variables).append(entry)
    return functions, variables, startup


class Imports(TypedDict):
    binary: str
    libraries: list[dict[str, object]]
    functions: list[Symbol]
    variables: list[Symbol]
    startup: list[str]


def imports_of(name: str, allowed: Allowed, known: list[str]) -> tuple[Imports, list[str]]:
    """What one binary imports, and what in it the subject does not authorize."""
    binary = ROOT / name
    libraries = needed(binary)
    functions, variables, startup = classify(binary, allowed)
    failures = [f"{name}: library {lib}" for lib in libraries if lib not in known]
    failures += [f"{name}: function {f['name']}" for f in functions if not f["authorized"]]
    imports: Imports = {
        "binary": name,
        "libraries": [{"name": lib, "authorized": lib in known} for lib in libraries],
        "functions": functions,
        "variables": variables,
        "startup": startup,
    }
    return imports, failures


def runner() -> str:
    release = platform.freedesktop_os_release().get("PRETTY_NAME", "")
    return f"{platform.system()} {platform.machine()}, {release}"


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit("usage: check_subject.py OUTPUT.json")
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        sys.exit("check_subject.py: my_sokoban is delivered for x86-64 Linux, run it there")
    allowed = read_allowed()
    rules = check_makefile()
    known = [C_LIBRARY, *allowed["libraries"]]
    main_imports, main_failures = imports_of(BINARY, allowed, known)
    bonus_imports, bonus_failures = imports_of(BONUS, allowed, known)
    failures = [f"Makefile rule {rule}" for rule, works in rules.items() if not works]
    failures += main_failures + bonus_failures
    report = {
        "commit": os.environ.get("GITHUB_SHA") or run(["git", "rev-parse", "HEAD"]).strip(),
        "runner": runner(),
        "image": os.environ.get("CHECK_IMAGE", ""),
        "compiler": run(["cc", "--version"]).splitlines()[0],
        **main_imports,
        "bonus": bonus_imports,
        "makefile": rules,
        "allowed": allowed,
        "passed": not failures,
    }
    Path(sys.argv[1]).write_text(json.dumps(report, indent=2) + "\n")
    for imports in (main_imports, bonus_imports):
        names = " ".join(f["name"] for f in imports["functions"])
        print(f"{imports['binary']}: {len(imports['functions'])} functions imported: {names}")
    for failure in failures:
        print(f"NOT ALLOWED BY THE SUBJECT: {failure}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
