#!/usr/bin/env python3
"""Normalise formatting: clang-format for C++, a small set of Markdown rules.

Formatting rules that are enforced here (all of them are no-ops on already
formatted files, so the script is idempotent):

C++      clang-format using the repository .clang-format (GCC/Clang style).
Markdown * trailing whitespace removed;
         * runs of 2+ blank lines collapsed to one;
         * exactly one blank line around fenced code blocks;
         * a space after every '#' in an ATX heading;
         * file ends with a single newline.

Code fences are protected: blank-line collapsing never rewrites the inside of a
block, so pasted output stays byte-accurate.

Usage:
    python scripts/format.py           # rewrite files in place
    python scripts/format.py --check   # exit 1 if anything would change (CI)
"""

from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SKIP_DIRS = {"build", ".git", "logs", "node_modules", ".cache"}
CPP_SUFFIXES = {".cpp", ".hpp", ".cc", ".h"}
HEADING = re.compile(r"^(#{1,6})([^#\s])")
FENCE = re.compile(r"^\s*```")


def tracked_files(suffixes: set[str]) -> list[Path]:
    result = []
    for path in ROOT.rglob("*"):
        if not path.is_file() or path.suffix not in suffixes:
            continue
        parts = path.relative_to(ROOT).parts
        if any(part in SKIP_DIRS or part.startswith("build-") for part in parts):
            continue
        result.append(path)
    return sorted(result)


def normalize_markdown(text: str) -> str:
    lines = [line.rstrip() for line in text.splitlines()]
    out: list[str] = []
    in_fence = False

    for line in lines:
        if FENCE.match(line):
            if not in_fence and out and out[-1] != "":
                out.append("")
            in_fence = not in_fence
            out.append(line)
            if not in_fence:
                out.append("")
            continue
        if not in_fence:
            line = HEADING.sub(r"\1 \2", line)
        out.append(line)

    # Collapse 2+ blank lines outside fences, then trim the edges.
    collapsed: list[str] = []
    in_fence = False
    for line in out:
        if FENCE.match(line):
            in_fence = not in_fence
        if line == "" and not in_fence and collapsed and collapsed[-1] == "":
            continue
        collapsed.append(line)

    while collapsed and collapsed[0] == "":
        collapsed.pop(0)
    while collapsed and collapsed[-1] == "":
        collapsed.pop()
    return "\n".join(collapsed) + "\n"


def format_cpp(check: bool) -> list[str]:
    if not shutil.which("clang-format"):
        print("clang-format not found on PATH; skipping C++ files", file=sys.stderr)
        return []
    changed = []
    for path in tracked_files(CPP_SUFFIXES):
        before = path.read_text(encoding="utf-8")
        formatted = subprocess.run(
            ["clang-format", str(path)], capture_output=True, text=True, check=False
        ).stdout
        if formatted == before:
            continue
        changed.append(str(path.relative_to(ROOT)))
        if not check:
            path.write_text(formatted, encoding="utf-8", newline="\n")
    return changed


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true",
                        help="report files that would change instead of writing")
    parser.add_argument("--no-cpp", action="store_true", help="skip clang-format")
    args = parser.parse_args()

    changed = [] if args.no_cpp else format_cpp(args.check)

    for path in tracked_files({".md"}):
        original = path.read_text(encoding="utf-8")
        normalized = normalize_markdown(original)
        if normalized != original:
            changed.append(str(path.relative_to(ROOT)))
            if not args.check:
                path.write_text(normalized, encoding="utf-8", newline="\n")

    if not changed:
        print("format: nothing to change")
        return 0

    verb = "would change" if args.check else "formatted"
    print(f"format: {len(changed)} file(s) {verb}")
    for name in changed:
        print("  " + name)
    return 1 if args.check else 0


if __name__ == "__main__":
    sys.exit(main())
