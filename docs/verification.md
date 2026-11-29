# 质量证据链

> 这份文档回答一个问题：**凭什么相信这个仓库里的说法？**
> 每一条主张都对应一个可执行命令和一份产物；没有「我觉得」「应该没问题」。

## 一、当前状态

| 主张 | 数值 / 状态 | 证据 | 复现 |
|------|-------------|------|------|
| 代码能编译，且零警告 | GCC 13.2 / Clang 17.0，`-Werror` | 本地两套工具链全量构建 | `python scripts/verify.py --full` |
| 行为正确 | **101 个用例 / 9 个套件全绿** | `ctest` | `cmake --build build && ctest --test-dir build` |
| 关键路径被覆盖 | **99.2%**（494 / 498 行） | [coverage.md](coverage.md) | `python scripts/coverage.py` |
| 性能主张有实测 | 6 组 suite、27 个测量 | [benchmarks.md](benchmarks.md) | `python scripts/bench.py` |
| 静态检查干净 | 0 warning（8 个实现文件） | `.clang-tidy` | `clang-tidy -p build-clang labs/*/src/*.cpp` |
| 文档没有死链 | 0 broken（全部相对链接） | 本仓库 `scripts/verify.py` 的 `link-check` 步骤 | `python scripts/verify.py` |
| 格式统一 | `format.py --check` 通过（clang-format 17） | `scripts/format.py` + CI `format` job | `python scripts/format.py --check` |
| 手动内存管理无泄漏/UB | ASan + UBSan job 通过 | `.github/workflows/ci.yml` | 见 CI 的 `sanitizers` job |
| 无容器/迭代器误用 | `_GLIBCXX_DEBUG` 下 9/9 通过 | CI `debug-iterators` job | `python scripts/verify.py --full` |

> 覆盖率只统计 `labs/*/src/*.cpp`。未覆盖的 4 行是 `switch` 的 `return "?"` / `return "UNKNOWN"`
> 防御分支——对 `enum class` 而言不可达，删掉会破坏 `-Wreturn-type`。
> 头文件里的内联成员（`Matrix<T>`、`String::c_str()` 等）不计入，因为 gcov 会把它们
> 记到每个包含它的翻译单元，汇总会重复计数。

## 二、环境

```text
OS      Windows 11 (26100)
编译器   GCC 13.2.0 (MinGW-w64 UCRT) / Clang 17.0.6
CMake   3.28.2
CPU     AMD64 Family 25（16 硬件线程）
```

CI 覆盖 Linux（GCC、Clang）与 macOS（Clang）。Windows/MSVC 未在本仓库的 CI 中验证，
但代码没有使用平台相关扩展（`bench` 里的 `asm` 屏障对非 GCC/Clang 有降级分支）。

## 三、每个实验的验证方式

| 实验 | 用例数 | 覆盖 | 关键断言 |
|------|--------|------|----------|
| lab01 类型与结构体 | 13 | 97.3% | 52 张牌全量往返解析、A 的软硬点数、`enum class` 不可隐式转 `int` |
| lab02 Streams | 8 | 100% | CRLF 行尾、注释行仍占行号、最后一行无换行也能读到 |
| lab03 容器 | 8 | 100% | 非法输入抛 `invalid_argument` 且消息含行号、平分按名字排序 |
| lab04 迭代器 | 12 | 100% | 自定义迭代器满足 `iterator_traits`、`accumulate(IntRange(1,11))==55` |
| lab05 类与运算符 | 14 | 100% | 转账失败后双方余额不变、`live_accounts` 归零、`2 * price` 可编译 |
| lab06 类模板 | 12 | 头文件 | `Matrix(2,2,{1,2,3,4})` 推导为 `Matrix<int>`、const 访问返回 `const int&` |
| lab07 Lambda | 9 | 100% | 按值捕获是快照、两个计数器互不影响、Top-K 平分按字母序 |
| lab08 特殊成员函数 | 11 | 100% | 深拷贝独立、`s += s` 别名安全、`vector` 扩容 0 次拷贝 |
| lab09 optional/RAII | 14 | 98.9% | `to_int(" 42")` 返回空、`TempFile` 离开作用域后文件消失、树只能移动 |

## 四、一次真实的失败记录（CI 首轮）

首轮 CI 三个 clang 任务在 Build 阶段失败，g++ 任务通过。根因不是逻辑错误，而是
**clang 比 gcc 更严格的 `-Wall` 检查**，而项目开了 `-Werror`：

| 警告 | 位置 | 为什么 gcc 没报 | 修法 |
|------|------|-----------------|------|
| `-Wunused-lambda-capture` | `lab07` 的 `[min_length]` | `const` 整型常量在 C++20 下可被常量折叠，捕获是多余的 | 把变量改成非 `const`，让捕获成为必要 |
| `-Wself-assign-overloaded` | `lab08` 的 `b = b;` | 该警告是 clang 独有的 | 改为通过引用别名自赋值，语义不变 |

修完后本地用 Clang 17 + `-Werror` 全量构建，**零警告、9/9 通过**。这条记录保留在这里，
因为它比「一次就成功」更能说明验证流程真的在起作用。

## 五、这份文档没有证明什么

诚实地列出来，避免过度声称：

1. **没有证明算法最优。** 基准只比较「同一问题的两种写法」，没有和别的库横向对比。
2. **没有证明可移植到 MSVC。** 代码是标准 C++20，但没有在 MSVC 上跑过。
3. **没有证明笔记覆盖了课程的每个细节。** 笔记是「按自己的理解重写」，不是逐字讲义。
4. **覆盖率不等于正确性。** 99.2% 的行覆盖说明「几乎没有没跑过的代码」，
   但边界条件、并发、异常安全仍然依赖 101 个用例的设计质量。

## 六、内容层面的自我订正

代码有测试兜底，笔记没有编译器。所以笔记里每一条「标准规定……」都值得怀疑一次。
下面这条是初稿写错、后来实测纠正的：

**初稿**：`const std::string& r = S{"x"}.name;` 不会延长临时对象 `S` 的生命周期。

**实测**：

```cpp
struct S { std::string name; ~S() { std::cout << "~S()\n"; } };
{
  const std::string& c = S{"x"}.name;
  std::cout << "still alive: " << c << "\n";
}
```

输出顺序是 `still alive` 在前、`~S()` 在后——`S` 的生命周期确实被延长了。标准里延长的是
「被绑定子对象的**完整对象**」，不是「直接绑定的那个对象」。真正不延长的只有三类：
用临时对象初始化**引用成员**（只活到构造函数结束）、**解引用临时智能指针**、
以及返回局部变量的引用。

**处理**：已重写 [`notes/03`](../notes/03-initialization-and-references.md) 的对应段落，
并给出可运行的判断方法，而不是让读者背结论。

> 这类订正如果藏在 commit 历史里没有意义。写在这里，是为了说明「笔记的可信度」也需要证据。
