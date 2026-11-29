# CS106L: Standard C++ — 笔记与实验

> 一份跟随 **Stanford CS106L (2026 Fall)** 课表逐讲整理的 C++ 学习仓库：
> 16 篇讲义笔记 + 9 个可编译、可测试的实验，全部代码在 C++20 下通过 `-Wall -Wextra -Wpedantic`。

[CS106L](https://web.stanford.edu/class/cs106l/) 是 Stanford 的一门 1 学分课程，专门讲
**现代 C++**（而不是 C 风格 C++）：类型系统、流、容器、迭代器、模板、类与特殊成员函数、
移动语义、RAII 与智能指针。它的价值在于把「语法」讲成「设计」——为什么 C++ 要这样设计，
以及这些设计如何影响你写出的代码。

这个仓库是我自己的学习产物：

- `notes/` —— 每讲一篇笔记，重点不是抄 slides，而是**把 slides 背后的 why 讲清楚**，
  并给出可以直接编译运行的最小示例、常见陷阱和自测题。
- `labs/` —— 与讲次对应的 9 个实验。每题都有规格说明（README）、参考实现、demo 和单元测试，
  可以用 `ctest` 一键验证。

> 声明：本项目**不是** Stanford 官方材料，也不包含官方作业答案。实验题目为配合笔记自编，
> 难度与课内 activity 相当；课件的版权归 Stanford CS106L 教学团队所有。

---

## 目录结构

```text
cs106l-notes-labs/
├── README.md
├── CMakeLists.txt              # 顶层构建：C++20 + 严格告警 + CTest
├── common/                     # 极简测试框架（无第三方依赖）
│   ├── test_framework.hpp
│   ├── test_framework.cpp
│   └── test_main.cpp
├── notes/                      # 16 篇讲义笔记
│   ├── 00-cheatsheet.md        # 现代 C++ 速查表
│   ├── 01-welcome.md
│   ├── ...
│   └── 16-raii-smart-pointers.md
├── labs/                       # 9 个实验
│   ├── lab01-types-and-structs/
│   ├── lab02-streams/
│   ├── ...
│   └── lab09-optional-raii-smart-pointers/
└── .github/workflows/ci.yml    # Linux/macOS × GCC/Clang 矩阵 + ASan
```

每个 lab 的内部结构一致：

```text
labXX-topic/
├── README.md          # 任务规格、思路提示、验收标准、思考题
├── include/           # 头文件（接口即文档）
├── src/               # 实现
├── tests/             # 单元测试
└── main.cpp           # 可直接运行的小 demo
```

---

## 学习路线

课表取自 2026 Fall 官方 schedule（共 16 讲，第 13 讲停课，第 8 周结课）。
「对应实验」是我按知识点搭配的，不要求与讲次严格同步。

| # | 主题 | 笔记 | 对应实验 |
|---|------|------|----------|
| 1 | Welcome! | [01](notes/01-welcome.md) | [lab01](labs/lab01-types-and-structs) |
| 2 | Types & Structs | [02](notes/02-types-and-structs.md) | lab01 |
| 3 | Initialization & References | [03](notes/03-initialization-and-references.md) | lab01 |
| 4 | Streams | [04](notes/04-streams.md) | [lab02](labs/lab02-streams) |
| 5 | Containers | [05](notes/05-containers.md) | [lab03](labs/lab03-containers) |
| 6 | Iterators & Pointers | [06](notes/06-iterators-and-pointers.md) | [lab04](labs/lab04-iterators-and-algorithms) |
| 7 | Classes | [07](notes/07-classes.md) | [lab05](labs/lab05-classes) |
| 8 | Class Templates & Const Correctness | [08](notes/08-class-templates-and-const.md) | [lab06](labs/lab06-class-templates) |
| 9 | Function Templates | [09](notes/09-function-templates.md) | lab06 |
| 10 | Functions & Lambdas | [10](notes/10-functions-and-lambdas.md) | [lab07](labs/lab07-functions-and-lambdas) |
| 11 | Operator Overloading & Static | [11](notes/11-operator-overloading-and-static.md) | lab05 |
| 12 | Special Member Functions | [12](notes/12-special-member-functions.md) | [lab08](labs/lab08-special-member-functions) |
| 13 | *No class* | — | — |
| 14 | Move Semantics | [14](notes/14-move-semantics.md) | lab08 |
| 15 | `std::optional` & Type Safety | [15](notes/15-optional-and-type-safety.md) | [lab09](labs/lab09-optional-raii-smart-pointers) |
| 16 | RAII, Smart Pointers & Building C++ Projects | [16](notes/16-raii-smart-pointers.md) | lab09 |
| — | 速查表 | [00](notes/00-cheatsheet.md) | — |

### 实验一览

| 实验 | 主题 | 覆盖讲次 | 核心考点 |
|------|------|----------|----------|
| [lab01](labs/lab01-types-and-structs) | 类型、结构体与值语义 | 2–3 | `enum class`、`optional`、`struct` vs `class` |
| [lab02](labs/lab02-streams) | Streams 与文本解析 | 4 | 状态位、`getline`、CRLF、`stringstream` |
| [lab03](labs/lab03-containers) | 容器选型与排行榜 | 5 | `vector`/`map`/`set` 的复杂度与失效 |
| [lab04](labs/lab04-iterators-and-algorithms) | 迭代器与 STL 算法 | 6 | 手写 `input_iterator`、`iterator_traits` |
| [lab05](labs/lab05-classes) | 类、封装与运算符重载 | 7, 11 | 不变式、`operator<=>`、`static` 计数 |
| [lab06](labs/lab06-class-templates) | 类模板与 const 正确性 | 8–9 | 模板实例化、CTAD、const 重载 |
| [lab07](labs/lab07-functions-and-lambdas) | 函数与 Lambda | 10 | 捕获语义、`mutable`、严格弱序 |
| [lab08](labs/lab08-special-member-functions) | 特殊成员函数与移动 | 12, 14 | Rule of Five、`noexcept`、copy-and-swap |
| [lab09](labs/lab09-optional-raii-smart-pointers) | optional、RAII 与智能指针 | 15–16 | RAII、`unique_ptr`/`shared_ptr`、所有权 |

---

## 构建与测试

依赖：CMake ≥ 3.16、支持 C++20 的编译器（GCC ≥ 11 / Clang ≥ 14 / MSVC 19.30+）。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
```

跑单个实验的 demo：

```bash
./build/labs/lab02-streams/lab02_demo labs/lab02-streams/data/sample.log
```

只跑某个测试用例（支持前缀过滤）：

```bash
./build/labs/lab02-streams/lab02_tests --filter streams
```

没有 CMake 也可以单独编译：

```bash
g++ -std=c++20 -Wall -Wextra -Wpedantic -I labs/lab02-streams/include \
    labs/lab02-streams/src/*.cpp labs/lab02-streams/tests/*.cpp common/*.cpp -o lab02
```

### 开启地址消毒器 / 未定义行为检查

```bash
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DCS106L_SANITIZE=ON
cmake --build build-asan -j && ctest --test-dir build-asan --output-on-failure
```

`-DCS106L_SANITIZE=ON` 会加上 `-fsanitize=address,undefined -fno-omit-frame-pointer`，
用于验证实验里的手动内存管理（`lab08`）确实没有泄漏和 UB。

---

## 笔记的写法约定

- 标准版本：以 **C++20** 为准，涉及 C++23/26 的地方会明确标注。
- 所有代码片段都能过编译；关键片段在 `notes/` 里用完整函数体而不是伪代码。
- 每篇笔记固定四段：**这一讲想解决什么问题 → 核心概念 → 陷阱（Pitfall）→ 自测题**。
- 术语保留英文（`RAII`、`lvalue`、`copy elision`），因为查文档时你需要这些词。

## 参考资源

- 课程主页：<https://web.stanford.edu/class/cs106l/>
- 课内 activity：<https://www.106l.com/>
- 标准参考：<https://en.cppreference.com/w/>
- 核心指南：<https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines>
- 推荐书目：《Effective Modern C++》(Scott Meyers)、《C++ Primer》(Lippman)

## License

代码以 [MIT](LICENSE) 发布；笔记文本采用 CC BY-NC-SA 4.0，转载请注明出处。
