# 行覆盖率

> 由 `python scripts/coverage.py` 自动生成，请勿手改。
> 最近一次运行：2026-11-29 23:47 ｜ 工具：gcov（GCC） ｜ 统计口径：`labs/*/src/*.cpp`

**总计：494 / 498 行 = 99.2%**

| 文件 | 覆盖 | 行数 | 覆盖率 |
|------|------|------|--------|
| `labs/lab01-types-and-structs/src/card.cpp` | 109 | 112 | 97.3% |
| `labs/lab02-streams/src/streams_lab.cpp` | 65 | 65 | 100.0% |
| `labs/lab03-containers/src/race_stats.cpp` | 52 | 52 | 100.0% |
| `labs/lab04-iterators-and-algorithms/src/range_algorithms.cpp` | 40 | 40 | 100.0% |
| `labs/lab05-classes/src/bank.cpp` | 50 | 50 | 100.0% |
| `labs/lab07-functions-and-lambdas/src/search.cpp` | 25 | 25 | 100.0% |
| `labs/lab08-special-member-functions/src/string.cpp` | 64 | 64 | 100.0% |
| `labs/lab09-optional-raii-smart-pointers/src/safety.cpp` | 89 | 90 | 98.9% |

## 口径说明

- 只统计**实验实现文件**：`labs/*/src/*.cpp`。`common/` 是测试框架本身，它的错误报告分支只有在测试失败时才会执行，计入总分会误导。
- 头文件里的内联成员函数（如 `Matrix<T>`、`String` 的 `c_str()`）会被 gcov 记到每个包含它的翻译单元，单独汇总会重复计数，因此不计入上表。
- `labs/*/tests/*` 是测试代码，不计入覆盖率——它的价值是「有没有覆盖别人」，本身被覆盖多少没有意义。
- 覆盖率是**必要不充分**条件：100% 行覆盖不代表边界条件都对，所以本仓库还保留 9 组行为测试 + ASan/UBSan CI。
