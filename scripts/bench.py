#!/usr/bin/env python3
"""Build and run the micro-benchmarks, then regenerate docs/benchmarks.md.

The output file is generated, never hand-edited: every number in
docs/benchmarks.md comes from a run of `cs106l_bench --csv` on the machine that
executed this script. A timestamped log is written to logs/ so a result can
always be traced back to the command that produced it.

Usage:
    python scripts/bench.py              # configure (if needed), build, run, write docs
    python scripts/bench.py --no-build   # just run the existing binary
    python scripts/bench.py --quick      # skip the slowest suites
"""

from __future__ import annotations

import argparse
import csv
import datetime as dt
import io
import os
import platform
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD_DIR = ROOT / "build-bench"
OUT_DOC = ROOT / "docs" / "benchmarks.md"
LOG_DIR = ROOT / "logs"

# (title, suite, numerator case, denominator case, one-line reading)
COMPARISONS = [
    ("遍历：list / vector", "sequence", "traverse list (2M int)", "traverse vector (2M int)",
     "连续内存的缓存局部性"),
    ("头部插入：vector / deque", "front-insert", "20k inserts at front: vector",
     "20k inserts at front: deque", "vector 头部插入要搬移全部元素"),
    ("头部插入：list / deque", "front-insert", "20k inserts at front: list",
     "20k inserts at front: deque", "list 每插一个节点就分配一次"),
    ("查找：map / unordered_map", "lookup", "2M hits in map (200k keys)",
     "2M hits in unordered_map (200k keys)", "树高 log n vs 哈希均摊 O(1)"),
    ("扩容：不 reserve / reserve", "growth", "1M push_back without reserve",
     "1M push_back with reserve", "重复分配 + 搬移旧元素"),
    ("扩容：移动构造不 noexcept / noexcept", "noexcept-move",
     "vector<ThrowingMove> growth (copies on reallocation)",
     "vector<NoexceptMove> growth (no copies)", "move_if_noexcept 退化为拷贝"),
    ("string 拷贝：长度 16 / 15", "string", "copy 20k strings of length 16",
     "copy 20k strings of length 15", "SSO 边界：一旦超过就堆分配"),
    ("排序比较器：函数指针 / lambda", "sort", "sort 200k int with function pointer",
     "sort 200k int with lambda", "间接调用无法内联"),
]


def display(path: Path) -> str:
    """Path relative to the repo when possible, absolute otherwise."""
    try:
        return str(path.relative_to(ROOT))
    except ValueError:
        return str(path)


def log(message: str) -> None:
    print(message, flush=True)


def run(command: list[str], log_path: Path, check: bool = True) -> subprocess.CompletedProcess:
    log("$ " + " ".join(command))
    completed = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    with log_path.open("a", encoding="utf-8") as handle:
        handle.write("$ " + " ".join(command) + "\n")
        handle.write(completed.stdout)
        if completed.stderr:
            handle.write("[stderr]\n" + completed.stderr)
        handle.write(f"[exit {completed.returncode}]\n\n")
    if check and completed.returncode != 0:
        log(completed.stdout[-4000:])
        log(completed.stderr[-4000:])
        raise SystemExit(f"command failed: {' '.join(command)}")
    return completed


def configure(log_path: Path) -> None:
    if (BUILD_DIR / "CMakeCache.txt").exists():
        return
    command = ["cmake", "-S", str(ROOT), "-B", str(BUILD_DIR), "-DCMAKE_BUILD_TYPE=Release",
               "-DCS106L_BUILD_BENCH=ON"]
    if sys.platform == "win32":
        # The default generator on Windows may target a toolchain that is not
        # installed; MinGW Makefiles matches the GCC this repo is tested with.
        command[1:1] = ["-G", "MinGW Makefiles"]
    run(command, log_path)


def bench_binary() -> Path:
    suffix = ".exe" if sys.platform == "win32" else ""
    return BUILD_DIR / "bench" / f"cs106l_bench{suffix}"


def build(log_path: Path) -> None:
    configure(log_path)
    run(["cmake", "--build", str(BUILD_DIR), "--target", "cs106l_bench", "--parallel"], log_path)


def parse_csv(text: str) -> list[dict[str, str]]:
    rows = [row for row in csv.reader(io.StringIO(text)) if row and len(row) >= 5]
    header, body = rows[0], rows[1:]
    return [dict(zip(header, row)) for row in body]


def machine_line() -> str:
    system = platform.system()
    release = platform.release()
    machine = platform.machine()
    cpu = platform.processor() or "unknown CPU"
    if cpu.lower() in {"amd64", "x86_64", "arm64", "aarch64"}:
        return f"{system} {release} / {machine}"
    return f"{system} {release} / {machine} / {cpu}"


def find(rows: list[dict[str, str]], suite: str, case: str) -> dict[str, str] | None:
    for row in rows:
        if row["suite"] == suite and row["case"] == case:
            return row
    return None


def fmt(value: str) -> str:
    number = float(value)
    if abs(number) >= 100:
        return f"{number:,.0f}"
    if abs(number) >= 10:
        return f"{number:.1f}"
    return f"{number:.2f}"


def render(rows: list[dict[str, str]], env: str, quick: bool) -> str:
    now = dt.datetime.now().strftime("%Y-%m-%d %H:%M")
    lines: list[str] = []
    lines.append("# 微基准：本仓库的性能主张都可以复现\n")
    lines.append("> 本文件由 `python scripts/bench.py` **自动生成**，请勿手改。")
    lines.append(f"> 最近一次运行：{now} ｜ 机器：{machine_line()}")
    lines.append(f"> 工具链：{env}")
    lines.append("")
    lines.append("这里的数字只回答一个问题：**两个实现谁更快、大致快多少**。")
    lines.append("它们不是对你机器的性能承诺——换 CPU、换标准库实现，绝对值都会变，"
                 "但数量级的差距通常稳定。\n")

    lines.append("## 复现方式\n")
    lines.append("```bash")
    lines.append("python scripts/bench.py          # 配置 + 构建 + 运行 + 重新生成本文件")
    lines.append("python scripts/bench.py --quick  # 跳过最慢的几组")
    lines.append("```\n")
    lines.append("底层就是 `bench/bench_main.cpp` 这个 target，可以直接跑：\n")
    lines.append("```bash")
    lines.append("cmake -S . -B build-bench -DCMAKE_BUILD_TYPE=Release && cmake --build build-bench")
    lines.append("./build-bench/bench/cs106l_bench            # 人类可读表格")
    lines.append("./build-bench/bench/cs106l_bench --csv      # 供脚本解析")
    lines.append("```\n")

    lines.append("## 读数\n")
    lines.append("| 对比 | 倍数 | 单位 | 原因 |")
    lines.append("|------|------|------|------|")
    for title, suite, numerator, denominator, reading in COMPARISONS:
        a = find(rows, suite, numerator)
        b = find(rows, suite, denominator)
        if not a or not b:
            continue
        ratio = float(a["value"]) / float(b["value"])
        lines.append(f"| {title} | **{ratio:.1f}×** | {a['unit']} | {reading} |")
    lines.append("")

    facts = [row for row in rows if row["suite"] == "facts"]
    if facts:
        lines.append("### 编译期就能确定的事实\n")
        lines.append("| 项 | 值 |")
        lines.append("|----|----|")
        for row in facts:
            lines.append(f"| `{row['case']}` | {fmt(row['value'])} {row['unit']} |")
        lines.append("")

    lines.append("## 全部数据\n")
    lines.append("| suite | case | value | unit |")
    lines.append("|-------|------|-------|------|")
    for row in rows:
        lines.append(f"| {row['suite']} | {row['case']} | {fmt(row['value'])} | {row['unit']} |")
    lines.append("")

    lines.append("## 方法论：为什么这些数字可信\n")
    lines.append("1. **取 5 次运行的最小值。** 噪声是单边的（别的进程只会让程序更慢），"
                 "最小值是最接近「真实成本」的估计量；平均值会被偶发调度拉高。")
    lines.append("2. **计时区外构造输入。** 例如排序基准先把随机数组拷进 buffer，再开始计时，"
                 "测的是比较器而不是 memcpy。")
    lines.append("3. **结果不会被优化掉。** 每个循环的结果都经过 `asm volatile(\"\" : : \"r,m\"(v) : \"memory\")` "
                 "屏障，编译器无法证明它无用。")
    lines.append("4. **固定随机种子。** 查找与排序使用固定种子，任何人重跑得到同一组输入。")
    lines.append("5. **强制 `-O2`。** 基准 target 自己加 `-O2`，即使你用 Debug 配置构建，"
                 "也不会得到慢 10 倍的假数据。")
    lines.append("6. **只比较、不排名。** 没有和别的库/语言横向对比，避免「用我的长处打你的短处」。")
    if quick:
        lines.append("\n> 本次运行使用了 `--quick`，部分 suite 被跳过。")
    lines.append("")
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--no-build", action="store_true", help="use the existing binary")
    parser.add_argument("--quick", action="store_true", help="skip the two slowest suites")
    parser.add_argument("--out", type=Path, default=OUT_DOC)
    args = parser.parse_args()

    LOG_DIR.mkdir(exist_ok=True)
    stamp = dt.datetime.now().strftime("%Y%m%d-%H%M%S")
    log_path = LOG_DIR / f"bench-{stamp}.log"
    log(f"log: {display(log_path)}")

    if not args.no_build:
        build(log_path)

    binary = bench_binary()
    if not binary.exists():
        raise SystemExit(f"missing benchmark binary: {binary}")

    command = [str(binary), "--csv"]
    if args.quick:
        command.append("--skip=front-insert,noexcept-move")
    result = run(command, log_path)
    rows = parse_csv(result.stdout)
    env = result.stderr.strip().removeprefix("cs106l_bench: ").strip() or "unknown"

    document = render(rows, env, args.quick)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(document, encoding="utf-8", newline="\n")
    log(f"wrote {display(args.out)} ({len(rows)} measurements)")
    log(f"env: {env}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
