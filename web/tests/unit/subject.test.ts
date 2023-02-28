import { readFileSync } from "node:fs";
import { describe, expect, it } from "vitest";
import { parseAllowed, parseRecording, shortSha, subjectCheck, summary } from "../../src/subject/recording";

const COMMIT = "0123456789abcdef0123456789abcdef01234567";

/** A recording as ci/check_subject.py writes it, with optional changes. */
function recording(changes: Record<string, unknown> = {}): Record<string, unknown> {
  return {
    commit: COMMIT,
    runner: "Linux x86_64, Debian GNU/Linux 13 (trixie)",
    image: "debian:trixie@sha256:3cda",
    compiler: "cc (Debian 14.2.0-19) 14.2.0",
    binary: "my_sokoban",
    libraries: [
      { name: "libncurses.so.6", authorized: true },
      { name: "libc.so.6", authorized: true },
    ],
    functions: [
      { name: "write", library: "libc.so.6", authorized: true },
      { name: "newterm", library: "libncurses.so.6", authorized: true },
    ],
    variables: [{ name: "stdscr", library: "libtinfo.so.6", authorized: false }],
    startup: ["__libc_start_main", "__gmon_start__"],
    makefile: { all: true, clean: true, fclean: true, re: true, bonus: true },
    bonus: {
      binary: "my_sokoban_bonus",
      libraries: [{ name: "libc.so.6", authorized: true }],
      functions: [{ name: "malloc", library: "libc.so.6", authorized: true }],
      variables: [],
      startup: [],
    },
    allowed: { libraries: ["libncurses.so.6"], functions: ["write"] },
    passed: true,
    ...changes,
  };
}

describe("subjectCheck", () => {
  it("verifies only a passing recording of the commit the site is built from", () => {
    expect(subjectCheck(recording(), COMMIT).state).toBe("verified");
  });

  it("says so when the recording comes from another commit", () => {
    expect(subjectCheck(recording(), "fedcba9876543210fedcba9876543210fedcba98")).toMatchObject({ state: "other-commit" });
  });

  it("cannot verify a site built outside CI", () => {
    expect(subjectCheck(recording(), undefined).state).toBe("unknown-build");
    expect(subjectCheck(recording(), "").state).toBe("unknown-build");
  });

  it("reports a failure the passed flag would hide", () => {
    expect(subjectCheck(recording({ functions: [{ name: "memset", library: "libc.so.6", authorized: false }] }), COMMIT).state).toBe("failed");
    expect(subjectCheck(recording({ libraries: [{ name: "libm.so.6", authorized: false }] }), COMMIT).state).toBe("failed");
    expect(subjectCheck(recording({ makefile: { all: true, re: false } }), COMMIT).state).toBe("failed");
    expect(subjectCheck(recording({ passed: false }), COMMIT).state).toBe("failed");
    const refusedBonus = { binary: "my_sokoban_bonus", libraries: [], functions: [{ name: "memset", library: "libc.so.6", authorized: false }] };
    expect(subjectCheck(recording({ bonus: refusedBonus }), COMMIT).state).toBe("failed");
  });

  it("treats a missing or malformed recording as none", () => {
    for (const raw of [undefined, null, [], {}, recording({ commit: 1 }), recording({ functions: [] }), recording({ variables: "x" }), recording({ startup: [1] })])
      expect(subjectCheck(raw, COMMIT).state).toBe("missing");
    expect(subjectCheck(recording({ functions: [{ name: "write" }] }), COMMIT).state).toBe("missing");
    expect(subjectCheck(recording({ bonus: { binary: "my_sokoban_bonus", functions: [] } }), COMMIT).state).toBe("missing");
  });
});

describe("the recording", () => {
  it("sorts functions and variables and keeps the image", () => {
    const parsed = parseRecording(recording());
    expect(parsed?.functions.map((entry) => entry.name)).toEqual(["newterm", "write"]);
    expect(parsed?.image).toBe("debian:trixie@sha256:3cda");
    expect(parsed?.makefile).toContainEqual({ rule: "re", works: true });
    expect(parseRecording(recording({ image: 3 }))?.image).toBe("");
  });

  it("reads the bonus build, and does without it in an older recording", () => {
    expect(parseRecording(recording())?.bonus).toEqual({
      binary: "my_sokoban_bonus",
      libraries: [{ name: "libc.so.6", authorized: true }],
      functions: [{ name: "malloc", library: "libc.so.6", authorized: true }],
    });
    expect(parseRecording(recording({ bonus: undefined }))?.bonus).toBeNull();
  });

  it("sums it up in one line", () => {
    const parsed = parseRecording(recording());
    expect(parsed && summary(parsed)).toBe("2 functions imported, all authorized by the subject");
    const refused = parseRecording(recording({ functions: [{ name: "printf", library: "libc.so.6", authorized: false }] }));
    expect(refused && summary(refused)).toBe("1 function imported, 1 not authorized by the subject");
    expect(shortSha(COMMIT)).toBe("0123456");
  });
});

describe("subject/allowed-functions.txt", () => {
  it("lists the libraries of ncurses and the functions of the subject", () => {
    const allowed = parseAllowed(readFileSync(new URL("../../../subject/allowed-functions.txt", import.meta.url), "utf8"));
    expect(allowed.libraries).toEqual(["libncurses.so.6", "libncursesw.so.6", "libtinfo.so.6"]);
    expect(allowed.functions).toEqual([
      "malloc", "free", "exit", "open", "fopen", "close", "fclose", "read", "fread", "write", "fwrite",
      "getline", "ioctl", "usleep", "sigaction", "signal", "stat", "lstat", "fstat",
    ]);
  });
});
