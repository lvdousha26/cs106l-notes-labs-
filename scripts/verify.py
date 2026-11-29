#!/usr/bin/env python3
"""One command that checks everything this repository claims.

Steps (default): link check -> configure -> build -> ctest.
`--full` adds: a second compiler (clang++), clang-tidy, and a benchmark smoke test.
`--coverage` adds: the gcov run that regenerates docs/coverage.md.

Every step's output is appended to logs/verify-<timestamp>.log, and the exit code
is non-zero if any step fails. Nothing is "assumed to work".

Usage:
    python scripts/verify.py
    python scripts/verify.py --full
    python scripts/verify.py --full --coverage
"""

from __future__ import annotations

import argparse
import datetime as dt
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parents[1]
LOG_DIR = ROOT / "logs"
BUILD = ROOT / "build"
BUILD_CLANG = ROOT / "build-clang"
BUILD_STLDEBUG = ROOT / "build-stldebug"

LINK = re.compile(r"!?\[[^\]]*\]\(([^)\s]+)\)")
FENCE = re.compile(r"```.*?```", re.S)
INLINE_CODE = re.compile(r"`[^`\n]*`")


class Reporter:
    def __init__(self, log_path: Path) -> None:
        self.log_path = log_path
        self.rows: list[tuple[str, bool, str]] = []

    def write(self, text: str) -> None:
        with self.log_path.open("a", encoding="utf-8") as handle:
            handle.write(text)

    def step(self, name: str, ok: bool, detail: str = "") -> None:
        self.rows.append((name, ok, detail))
        mark = "PASS" if ok else "FAIL"
        print(f"[{mark}] {name}" + (f" — {detail}" if detail else ""), flush=True)
        self.write(f"[{mark}] {name} — {detail}\n")

    def summary(self) -> int:
        failed = [row for row in self.rows if not row[1]]
        print("\n" + "=" * 72)
        for name, ok, detail in self.rows:
            print(f"{'PASS' if ok else 'FAIL':4}  {name:32} {detail}")
        print("=" * 72)
        print(f"{len(self.rows) - len(failed)}/{len(self.rows)} steps passed "
              f"(log: {self.log_path.relative_to(ROOT)})")
        return 0 if not failed else 1


def run(command: list[str], reporter: Reporter, cwd: Path = ROOT) -> subprocess.CompletedProcess:
    print("$ " + " ".join(command), flush=True)
    completed = subprocess.run(command, cwd=cwd, capture_output=True, text=True)
    reporter.write("$ " + " ".join(command) + "\n")
    reporter.write(completed.stdout)
    if completed.stderr:
        reporter.write("[stderr]\n" + completed.stderr)
    reporter.write(f"[exit {completed.returncode}]\n\n")
    return completed


def markdown_files() -> list[Path]:
    files = []
    for path in ROOT.rglob("*.md"):
        relative = path.relative_to(ROOT).as_posix()
        if relative.startswith(("build", ".git/", "logs/")):
            continue
        files.append(path)
    return files


def check_links(reporter: Reporter) -> tuple[bool, str]:
    broken: list[str] = []
    checked = 0
    for path in markdown_files():
        text = path.read_text(encoding="utf-8")
        # Links inside code fences / inline code are examples, not references.
        text = INLINE_CODE.sub("", FENCE.sub("", text))
        for match in LINK.finditer(text):
            target = match.group(1)
            if target.startswith(("http://", "https://", "mailto:", "#")):
                continue
            target = unquote(target.split("#", 1)[0])
            if not target:
                continue
            checked += 1
            resolved = (path.parent / target).resolve()
            if not resolved.exists():
                broken.append(f"{path.relative_to(ROOT).as_posix()} -> {target}")
    if broken:
        return False, f"{len(broken)} broken of {checked}: " + "; ".join(broken[:3])
    return True, f"{checked} relative links OK"


def configure(build_dir: Path, reporter: Reporter, compiler: str | None = None,
              extra: list[str] | None = None) -> None:
    if (build_dir / "CMakeCache.txt").exists():
        return
    command = ["cmake", "-S", str(ROOT), "-B", str(build_dir), "-DCMAKE_BUILD_TYPE=Debug",
               "-DCS106L_WERROR=ON"]
    if sys.platform == "win32":
        command[1:1] = ["-G", "MinGW Makefiles"]
    if compiler:
        command.append(f"-DCMAKE_CXX_COMPILER={compiler}")
    command.extend(extra or [])
    run(command, reporter)


def build_and_test(build_dir: Path, reporter: Reporter, label: str) -> tuple[bool, str]:
    extra = None
    compiler = None
    if label == "clang":
        compiler = "clang++"
    elif label == "stldebug":
        extra = ["-DCMAKE_CXX_FLAGS_DEBUG=-g -D_GLIBCXX_DEBUG -D_GLIBCXX_ASSERTIONS"]
    configure(build_dir, reporter, compiler, extra)
    built = run(["cmake", "--build", str(build_dir), "--parallel"], reporter)
    if built.returncode != 0:
        return False, "build failed"
    tested = run(["ctest", "--test-dir", str(build_dir), "--output-on-failure"], reporter)
    if tested.returncode != 0:
        return False, "tests failed"
    match = re.search(r"(\d+)% tests passed, \d+ tests failed out of (\d+)", tested.stdout)
    detail = f"{match.group(2)} suites green" if match else "tests passed"
    return True, detail


def tidy(reporter: Reporter) -> tuple[bool, str]:
    if not shutil.which("clang-tidy"):
        return True, "clang-tidy not installed, skipped"
    sources = sorted((ROOT / "labs").glob("*/src/*.cpp")) + [ROOT / "common/test_framework.cpp",
                                                             ROOT / "bench/bench_main.cpp"]
    warnings = 0
    for source in sources:
        completed = run(["clang-tidy", "-p", str(BUILD_CLANG), "--quiet", str(source)], reporter)
        warnings += sum(1 for line in completed.stdout.splitlines() if "warning:" in line)
    return warnings == 0, f"{len(sources)} files, {warnings} warnings"


def bench_smoke(reporter: Reporter) -> tuple[bool, str]:
    suffix = ".exe" if sys.platform == "win32" else ""
    binary = BUILD / "bench" / f"cs106l_bench{suffix}"
    if not binary.exists():
        return False, "benchmark target missing"
    completed = run([str(binary), "--filter", "facts"], reporter)
    return completed.returncode == 0, "facts suite ran"


def coverage(reporter: Reporter) -> tuple[bool, str]:
    completed = run([sys.executable, str(ROOT / "scripts" / "coverage.py"), "--no-build"], reporter)
    if completed.returncode != 0:
        return False, "coverage run failed"
    match = re.search(r"\(([\d.]+)%\)", completed.stdout)
    return True, f"{match.group(1)}% lines" if match else "coverage updated"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--full", action="store_true", help="also check clang, clang-tidy, bench")
    parser.add_argument("--coverage", action="store_true", help="regenerate docs/coverage.md")
    parser.add_argument("--no-build", action="store_true")
    args = parser.parse_args()

    LOG_DIR.mkdir(exist_ok=True)
    stamp = dt.datetime.now().strftime("%Y%m%d-%H%M%S")
    log_path = LOG_DIR / f"verify-{stamp}.log"
    reporter = Reporter(log_path)
    reporter.write(f"# verify {stamp}\n# cwd {ROOT}\n# python {sys.version}\n\n")
    print(f"log: {log_path.relative_to(ROOT)}")

    ok, detail = check_links(reporter)
    reporter.step("link-check", ok, detail)

    if not args.no_build:
        ok, detail = build_and_test(BUILD, reporter, "gcc")
        reporter.step("build+test (gcc, -Werror)", ok, detail)

        if args.full:
            ok, detail = build_and_test(BUILD_CLANG, reporter, "clang")
            reporter.step("build+test (clang, -Werror)", ok, detail)
            ok, detail = build_and_test(BUILD_STLDEBUG, reporter, "stldebug")
            reporter.step("build+test (_GLIBCXX_DEBUG)", ok, detail)
            ok, detail = tidy(reporter)
            reporter.step("clang-tidy", ok, detail)
            ok, detail = bench_smoke(reporter)
            reporter.step("benchmark smoke", ok, detail)

        if args.coverage:
            ok, detail = coverage(reporter)
            reporter.step("coverage", ok, detail)

    return reporter.summary()


if __name__ == "__main__":
    sys.exit(main())
