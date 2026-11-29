<div align="center">

# CS106L: Standard C++ · 笔记与实验

**把 Stanford CS106L（2026 Fall）的 16 讲写成 16 篇能读的笔记，把每个知识点写成 9 个能跑、能测、能测速的实验。**

[![CI](https://github.com/lvdousha26/cs106l-notes-labs-/actions/workflows/ci.yml/badge.svg)](https://github.com/lvdousha26/cs106l-notes-labs-/actions/workflows/ci.yml)
![C++](https://img.shields.io/badge/C%2B%2B-20-00599C)
![tests](https://img.shields.io/badge/tests-101%20cases-success)
![coverage](https://img.shields.io/badge/line%20coverage-99.2%25-brightgreen)
![license](https://img.shields.io/badge/license-MIT-blue)

<!-- 如果重命名仓库，记得同步上面 CI badge 的两处 URL -->

</div>

> An independent study repo for Stanford CS106L (Fall 2026): 16 Chinese lecture notes,
> 9 tested labs, reproducible micro-benchmarks, 99.2% line coverage, and a one-command
> verification script. Everything claimed here is backed by a command you can run.

## 这个仓库有什么不同

大多数课程笔记停在「把 slides 翻译一遍」。这个仓库想做四件事：

| | 做法 | 你能验证的方式 |
|---|------|----------------|
| **对齐真实课表** | 按 2026 Fall 官方 16 讲逐讲编号，第 13 讲停课就留空，不凑数 | 对照[课程主页](https://web.stanford.edu/class/cs106l/)的 schedule |
| **每个知识点都能跑** | 9 个实验，101 个用例，`ctest` 一条命令全绿 | `ctest --test-dir build` |
| **每个性能说法都有实测** | 6 组微基准、27 个测量，数字由脚本重新生成 | `python scripts/bench.py` |
| **自我审计** | 覆盖率、静态检查、死链检查、一次 CI 失败的复盘都写进文档 | `python scripts/verify.py --full` |

## 30 秒上手

```bash
git clone git@github.com:lvdousha26/cs106l-notes-labs-.git
cd cs106l-notes-labs

cmake -S . -B build && cmake --build build -j     # 编译 9 个实验 + 基准
ctest --test-dir build --output-on-failure        # 101 个用例
python scripts/verify.py --full                   # 链接 + 双编译器 + clang-tidy + 基准冒烟
```

没有 CMake 也行：

```bash
g++ -std=c++20 -Wall -Wextra -Wpedantic -I labs/lab02-streams/include \
    labs/lab02-streams/src/*.cpp labs/lab02-streams/tests/*.cpp common/*.cpp -o lab02
```

## 仓库数据

| 指标 | 数值 |
|------|------|
| 讲义笔记 | **16 篇**，约 4,260 行（含速查表与 20 条常见误解） |
| 实验 | **9 个**，101 个测试用例，9 个 CTest 套件 |
| 代码 | 约 4,170 行 C++20，两套编译器 `-Werror` 零警告 |
| 行覆盖率 | **99.2%**（494 / 498 行，见 [`docs/coverage.md`](docs/coverage.md)） |
| 微基准 | 6 组 suite、27 个测量（见 [`docs/benchmarks.md`](docs/benchmarks.md)） |
| 图表 | 4 张手绘 SVG，直接嵌在对应笔记里 |
| 文档死链 | 0（`scripts/verify.py` 的 link-check） |

## 目录结构

```text
cs106l-notes-labs/
├── notes/                    # 16 篇笔记（01–16，跳过停课的第 13 讲）
│   ├── 00-cheatsheet.md      # 速查表：类型/容器/迭代器/特殊成员/UB 清单
│   └── ...
├── labs/                     # 9 个实验：规格 README + 实现 + demo + 测试
│   └── lab0X-.../{README.md, include/, src/, tests/, main.cpp}
├── bench/bench_main.cpp      # 微基准：容器、字符串、noexcept、排序、sizeof
├── docs/
│   ├── benchmarks.md         # 由 scripts/bench.py 生成，勿手改
│   ├── coverage.md           # 由 scripts/coverage.py 生成，勿手改
│   ├── myths.md              # 20 条常见误解 + 每条的反证
│   ├── verification.md       # 质量证据链 + 一次 CI 失败复盘
│   └── diagrams/*.svg        # 4 张手绘矢量图
├── scripts/                  # bench.py / coverage.py / verify.py（都写 logs/）
├── common/                   # ~150 行测试框架，零第三方依赖
├── CMakeLists.txt            # C++20 + 严格告警 + CTest + ASan/覆盖率开关
└── CMakePresets.json         # default / ci / asan / coverage / release
```

## 课程地图

`notes/` 严格按 2026 Fall 课表编号；「配套实验」是我按知识点搭配的。

| # | 主题 | 笔记 | 实验 |
|---|------|------|------|
| 1 | Welcome! | [01](notes/01-welcome.md) | [lab01](labs/lab01-types-and-structs) |
| 2 | Types & Structs | [02](notes/02-types-and-structs.md) | lab01 |
| 3 | Initialization & References | [03](notes/03-initialization-and-references.md) | lab01 |
| 4 | Streams | [04](notes/04-streams.md) | [lab02](labs/lab02-streams) |
| 5 | Containers | [05](notes/05-containers.md) | [lab03](labs/lab03-containers) |
| 6 | Iterators & Pointers | [06](notes/06-iterators-and-pointers.md) | [lab04](labs/lab04-iterators-and-algorithms) |
| 7 | Classes | [07](notes/07-classes.md) | [lab05](labs/lab05-classes) |
| 8 | Class Templates & Const | [08](notes/08-class-templates-and-const.md) | [lab06](labs/lab06-class-templates) |
| 9 | Function Templates | [09](notes/09-function-templates.md) | lab06 |
| 10 | Functions & Lambdas | [10](notes/10-functions-and-lambdas.md) | [lab07](labs/lab07-functions-and-lambdas) |
| 11 | Operator Overloading & Static | [11](notes/11-operator-overloading-and-static.md) | lab05 |
| 12 | Special Member Functions | [12](notes/12-special-member-functions.md) | [lab08](labs/lab08-special-member-functions) |
| 13 | *No class* | — | — |
| 14 | Move Semantics | [14](notes/14-move-semantics.md) | lab08 |
| 15 | `std::optional` & Type Safety | [15](notes/15-optional-and-type-safety.md) | [lab09](labs/lab09-optional-raii-smart-pointers) |
| 16 | RAII, Smart Pointers & Building C++ Projects | [16](notes/16-raii-smart-pointers.md) | lab09 |
| — | 速查表 | [00](notes/00-cheatsheet.md) | — |

![迭代器类别与可用算法](docs/diagrams/iterator-hierarchy.svg)

### 实验一览

| 实验 | 主题 | 覆盖讲次 | 核心考点 |
|------|------|----------|----------|
| [lab01](labs/lab01-types-and-structs) | 类型、结构体与值语义 | 2–3 | `enum class`、`optional`、`struct` vs `class`、52 张牌全量往返 |
| [lab02](labs/lab02-streams) | Streams 与文本解析 | 4 | 状态位、`getline`、CRLF、`stringstream` |
| [lab03](labs/lab03-containers) | 容器选型与排行榜 | 5 | `vector`/`map`/`set` 的复杂度、`set<pair>` 做有序索引 |
| [lab04](labs/lab04-iterators-and-algorithms) | 迭代器与 STL 算法 | 6 | 手写 `input_iterator`、`iterator_traits`、erase-remove |
| [lab05](labs/lab05-classes) | 类、封装与运算符重载 | 7, 11 | 不变式、`operator<=>`、`static` 计数、`explicit` |
| [lab06](labs/lab06-class-templates) | 类模板与 const 正确性 | 8–9 | 模板实例化、CTAD、const 重载、header-only |
| [lab07](labs/lab07-functions-and-lambdas) | 函数与 Lambda | 10 | 捕获语义、`mutable`、严格弱序、`partial_sort` |
| [lab08](labs/lab08-special-member-functions) | 特殊成员函数与移动 | 12, 14 | Rule of Five、`noexcept`、别名安全、可观测的拷贝/移动次数 |
| [lab09](labs/lab09-optional-raii-smart-pointers) | optional、RAII 与智能指针 | 15–16 | RAII、`unique_ptr`/`shared_ptr`、所有权树 |

## 质量门

每一条都能在本地复现；[`docs/verification.md`](docs/verification.md) 记录了完整证据链，
包括**首轮 CI 失败的真实原因**（clang 比 gcc 多出的 `-Wunused-lambda-capture` 与
`-Wself-assign-overloaded`）。

| 关卡 | 标准 | 命令 |
|------|------|------|
| 构建 | GCC 13 / Clang 17，`-Wall -Wextra -Wpedantic` + `-Werror` | `python scripts/verify.py --full` |
| 测试 | 9 套件 / 101 用例全绿 | `ctest --test-dir build` |
| 内存安全 | ASan + UBSan（CI `sanitizers` job） | `cmake -S . -B build-asan -DCS106L_SANITIZE=ON` |
| 容器误用 | `_GLIBCXX_DEBUG` + `_GLIBCXX_ASSERTIONS` 全量测试 | `python scripts/verify.py --full` |
| 静态检查 | `.clang-tidy` 精选检查集，0 warning | `clang-tidy -p build-clang labs/*/src/*.cpp` |
| 覆盖率 | 99.2% 行覆盖（只统计实验实现） | `python scripts/coverage.py` |
| 性能数字 | 6 组基准、27 个测量，可重新生成 | `python scripts/bench.py` |
| 格式 | clang-format 17 + Markdown 规范化，`--check` 通过 | `python scripts/format.py --check` |
| 文档 | 全部相对链接无死链 | `python scripts/verify.py` |

```bash
# 预设构建（CMake >= 3.21）
cmake --preset ci && cmake --build --preset ci && ctest --preset default
cmake --preset asan && cmake --build --preset asan && ctest --preset asan
cmake --preset coverage && cmake --build --preset coverage   # 然后 python scripts/coverage.py
```

## 笔记怎么读

每篇固定五段，**从「这一讲想解决什么问题」开始**，而不是从语法开始：

1. **这一讲想解决什么问题** —— 没有这个动机，后面的语法只是记忆负担；
2. **核心概念** —— 带可编译的完整片段，不是伪代码；
3. **图表** —— 结构体填充、迭代器层级、移动语义、RAII 生命周期；
4. **陷阱** —— 每条都对应一个真实会踩的 bug（部分在实验里有反例测试）；
5. **自测题** —— 折叠答案，先自己答再展开。

配套读物：

- [`docs/myths.md`](docs/myths.md)：20 条「听起来合理但事实相反」的说法，每条给出反证；
- [`docs/benchmarks.md`](docs/benchmarks.md)：`std::vector` 比 `std::list` 快多少、SSO 边界在哪、
  `noexcept` 为什么值 2 倍性能；
- [`docs/verification.md`](docs/verification.md)：这个仓库的证据链，以及它**没有**证明什么。

## 环境要求

- CMake ≥ 3.16（用 presets 需要 ≥ 3.21 + [Ninja](https://ninja-build.org/)）
- GCC ≥ 11、Clang ≥ 14 或 MSVC 19.30+（C++20）
- Python ≥ 3.9（只用于 `scripts/`，不影响构建）

## 声明

本项目**不是** Stanford 官方材料，也不包含官方作业答案。实验题目为配合笔记自编，难度与课内
activity 相当；课件版权归 Stanford CS106L 教学团队所有。笔记中的错误与过度简化由我负责，
欢迎 issue 指正。

参考：[课程主页](https://web.stanford.edu/class/cs106l/) ·
[课内 activity](https://www.106l.com/) · [cppreference](https://en.cppreference.com/) ·
[C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)

## License

代码以 [MIT](LICENSE) 发布；笔记文本采用 CC BY-NC-SA 4.0，转载请注明出处。
