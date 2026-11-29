#!/usr/bin/env python3
"""Measure line coverage with gcov and write docs/coverage.md.

Only lab implementation files are counted (`labs/*/src/*.cpp`). `common/` is the
test harness itself; its failure-reporting branches only run when a test fails.
Header-only code (for example `lab06`'s Matrix) and inline members are excluded
on purpose: gcov attributes them to every translation unit that includes them,
so a "total" would double-count. The footnote in the generated document says so.

Usage:
    python scripts/coverage.py
    python scripts/coverage.py --no-build
"""

from __future__ import annotations

import argparse
import datetime as dt
import re
import shutil
import subprocess
import sys
import tempfile
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build-cov"
OUT_DOC = ROOT / "docs" / "coverage.md"
LOG_DIR = ROOT / "logs"


def display(path: Path) -> str:
    """Path relative to the repo when possible, absolute otherwise."""
    try:
        return str(path.relative_to(ROOT))
    except ValueError:
        return str(path)


def run(command: list[str], log_path: Path, check: bool = True) -> subprocess.CompletedProcess:
    print("$ " + " ".join(command), flush=True)
    completed = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    with log_path.open("a", encoding="utf-8") as handle:
        handle.write("$ " + " ".join(command) + "\n")
        handle.write(completed.stdout[-20000:])
        if completed.stderr:
            handle.write("[stderr]\n" + completed.stderr[-20000:])
        handle.write(f"[exit {completed.returncode}]\n\n")
    if check and completed.returncode != 0:
        print(completed.stdout[-3000:])
        print(completed.stderr[-3000:])
        raise SystemExit(f"command failed: {' '.join(command)}")
    return completed


def configure(log_path: Path) -> None:
    if (BUILD_DIR / "CMakeCache.txt").exists():
        return
    command = ["cmake", "-S", str(ROOT), "-B", str(BUILD_DIR), "-DCMAKE_BUILD_TYPE=Debug",
               "-DCS106L_COVERAGE=ON", "-DCS106L_BUILD_BENCH=OFF"]
    if sys.platform == "win32":
        command[1:1] = ["-G", "MinGW Makefiles"]
    run(command, log_path)


def is_counted(source: Path) -> bool:
    try:
        relative = source.resolve().relative_to(ROOT)
    except ValueError:
        return False
    parts = relative.parts
    return len(parts) >= 4 and parts[0] == "labs" and parts[2] == "src" and source.suffix == ".cpp"


def parse_gcov(path: Path) -> tuple[int, int]:
    """Returns (covered, instrumented) for executable lines."""
    covered = 0
    instrumented = 0
    # gcov line format: "<count>:<lineno>:<source>", where count is a number or
    # one of #####, =====, $$$$$, %%%%%, or "-" for non-executable lines.
    pattern = re.compile(r"^\s*(\d+|#####+|=====+|\$\$\$\$\$+|%%%%%+|-)(\*?)\s*:")
    for raw in path.read_text(encoding="utf-8", errors="replace").splitlines():
        match = pattern.match(raw)
        if not match:
            continue
        count = match.group(1)
        # "-" : no code on this line; "=====" / "$$$$$" / "%%%%%" : only
        # exception-handling edges, not ordinary statements.
        if count == "-" or count[0] in "=$%":
            continue
        instrumented += 1
        if count.startswith("#####") or count.startswith("====="):
            continue
        if count.endswith("*"):
            count = count[:-1]
        try:
            if int(count) > 0:
                covered += 1
        except ValueError:
            instrumented -= 1
    return covered, instrumented


def measure(log_path: Path) -> dict[Path, tuple[int, int]]:
    results: dict[Path, tuple[int, int]] = {}
    gcda_files = sorted(BUILD_DIR.rglob("*.gcda"))
    if not gcda_files:
        raise SystemExit("no .gcda files: was the build configured with CS106L_COVERAGE=ON?")

    by_directory: dict[Path, list[Path]] = defaultdict(list)
    for gcda in gcda_files:
        # "card.gcda" is a manual copy; the real object is "card.cpp.gcda".
        if "." not in gcda.name[: -len(".gcda")]:
            continue
        by_directory[gcda.parent].append(gcda)

    with tempfile.TemporaryDirectory(prefix="cs106l-gcov-") as workspace:
        for directory, files in by_directory.items():
            sandbox = Path(workspace) / str(abs(hash(str(directory))))
            sandbox.mkdir(parents=True, exist_ok=True)
            bare_names: list[str] = []
            for gcda in files:
                stem = gcda.name[: -len(".gcda")]
                gcno = gcda.with_suffix(".gcno")
                # gcov derives "x.gcno" from "x.gcda" by stripping the extension,
                # so "card.cpp.gcda" needs a "card.gcno" next to it.
                bare = stem.split(".")[0]
                bare_names.append(bare)
                shutil.copyfile(gcda, sandbox / f"{bare}.gcda")
                if gcno.exists():
                    shutil.copyfile(gcno, sandbox / f"{bare}.gcno")

            # No -b/-c: branch data interleaves "branch 0 taken 1" lines that are
            # not source lines and would corrupt a naive line count.
            completed = subprocess.run(["gcov", *[f"{b}.gcda" for b in bare_names]],
                                       cwd=sandbox, capture_output=True, text=True)
            with log_path.open("a", encoding="utf-8") as handle:
                handle.write(f"$ gcov in {sandbox}\n{completed.stdout[-8000:]}\n")

            for gcov_file in sandbox.glob("*.gcov"):
                lines = gcov_file.read_text(encoding="utf-8", errors="replace").splitlines(True)
                if not lines:
                    continue
                header = lines[0]
                if "Source:" not in header:
                    continue
                source = Path(header.split("Source:", 1)[1].strip())
                if not is_counted(source):
                    continue
                covered, instrumented = parse_gcov(gcov_file)
                if instrumented == 0:
                    continue
                previous = results.get(source, (0, 0))
                # A file compiled into several targets: keep the best run.
                results[source] = (max(previous[0], covered), max(previous[1], instrumented))
    return results


def render(results: dict[Path, tuple[int, int]]) -> str:
    total_covered = sum(c for c, _ in results.values())
    total_lines = sum(i for _, i in results.values())
    percent = 100.0 * total_covered / total_lines if total_lines else 0.0
    now = dt.datetime.now().strftime("%Y-%m-%d %H:%M")

    lines = ["# 行覆盖率\n",
             "> 由 `python scripts/coverage.py` 自动生成，请勿手改。",
             f"> 最近一次运行：{now} ｜ 工具：gcov（GCC） ｜ 统计口径：`labs/*/src/*.cpp`",
             ""]
    lines.append(f"**总计：{total_covered} / {total_lines} 行 = {percent:.1f}%**\n")
    lines.append("| 文件 | 覆盖 | 行数 | 覆盖率 |")
    lines.append("|------|------|------|--------|")
    for source in sorted(results):
        covered, instrumented = results[source]
        ratio = 100.0 * covered / instrumented if instrumented else 0.0
        lines.append(f"| `{source.relative_to(ROOT).as_posix()}` | {covered} | {instrumented} | {ratio:.1f}% |")
    lines.append("")
    lines.append("## 口径说明\n")
    lines.append("- 只统计**实验实现文件**：`labs/*/src/*.cpp`。`common/` 是测试框架本身，"
                 "它的错误报告分支只有在测试失败时才会执行，计入总分会误导。")
    lines.append("- 头文件里的内联成员函数（如 `Matrix<T>`、`String` 的 `c_str()`）会被 gcov 记到每个"
                 "包含它的翻译单元，单独汇总会重复计数，因此不计入上表。")
    lines.append("- `labs/*/tests/*` 是测试代码，不计入覆盖率——它的价值是「有没有覆盖别人」，"
                 "本身被覆盖多少没有意义。")
    lines.append("- 覆盖率是**必要不充分**条件：100% 行覆盖不代表边界条件都对，"
                 "所以本仓库还保留 9 组行为测试 + ASan/UBSan CI。")
    lines.append("")
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--no-build", action="store_true")
    parser.add_argument("--out", type=Path, default=OUT_DOC)
    args = parser.parse_args()

    LOG_DIR.mkdir(exist_ok=True)
    stamp = dt.datetime.now().strftime("%Y%m%d-%H%M%S")
    log_path = LOG_DIR / f"coverage-{stamp}.log"
    print(f"log: {display(log_path)}")

    if not args.no_build:
        configure(log_path)
        run(["cmake", "--build", str(BUILD_DIR), "--parallel"], log_path)
    run(["ctest", "--test-dir", str(BUILD_DIR), "--output-on-failure"], log_path)

    results = measure(log_path)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(render(results), encoding="utf-8", newline="\n")
    covered = sum(c for c, _ in results.values())
    total = sum(i for _, i in results.values())
    print(f"wrote {display(args.out)}: {covered}/{total} lines "
          f"({100.0 * covered / total:.1f}%)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
