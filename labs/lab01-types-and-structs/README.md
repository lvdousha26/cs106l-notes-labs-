# Lab 01 · 类型、结构体与值语义

> 对应讲次：[02 Types & Structs](../../notes/02-types-and-structs.md)、[03 Initialization & References](../../notes/03-initialization-and-references.md)
> 课内对应：Day 2「Build a hand of cards」

## 目标

用一副扑克牌把「类型设计」这件事走一遍：

1. 用 `enum class` 表达有限取值集合，体会它比 `enum` 强在哪；
2. 区分「没有不变式的小数据」(`struct`) 和「有不变式的抽象」(`class`)；
3. 用 `std::optional` 表达「可能失败但不是异常」的解析；
4. 写 `const` 成员函数，让对象在只读上下文中可用。

## 规格

头文件 [`include/card.hpp`](include/card.hpp) 已经给出接口，你需要实现 [`src/card.cpp`](src/card.cpp) 中标注的部分。

| 接口 | 语义 |
|------|------|
| `to_string(Rank)` / `to_string(Suit)` | `Rank` → `"2".."10" "J" "Q" "K" "A"`；`Suit` → `"Clubs"` 等 |
| `to_string(const Card&)` | 短格式，可被 `parse_card` 读回，如 `"AS"`、`"10H"` |
| `rank_value(Rank)` | 21 点的点数：J/Q/K 记 10，A 记 11，其余取面值 |
| `Hand::add` / `clear` / `size` / `empty` | 维护牌堆 |
| `Hand::best_total()` | **不超过 21 的最大点数和**；全都爆牌时返回最小点数和 |
| `Hand::is_blackjack()` | 恰好两张牌且点数为 21 |
| `parse_card(string_view)` | 解析 `"AS"`、`"10h"`、`"KD"`；非法输入返回 `std::nullopt` |

### 关键规则：A 的降级

A 先按 11 计。若总和 > 21，就**逐张**把 A 从 11 降到 1（每降一张总和减 10），
直到总和 ≤ 21 或者没有可降的 A 为止。

```text
A A A      -> 11+11+11 = 33 -> 13 -> 13（只能降两张，剩一张仍是 11）
A A A 9    -> 33+9=42 -> 32 -> 22 -> 12
K Q 2      -> 22（无 A 可降，爆牌）
```

## 实现提示

- `Hand` 内部用 `std::vector<Card>` 存牌，`best_total()` 在**每次调用时重新计算**。
  不要缓存总和——缓存会引入「忘了同步」的 bug，而这里的计算是 O(n)、n ≤ 11。
- `parse_card` 先按长度筛（2 或 3 个字符），再切出最后一位当花色；
  花色用 `std::toupper` 前先转 `unsigned char`，否则负的 `char` 是未定义行为。
- `suit_from_letter` / `rank_from_text` 返回 `std::optional`，让 `if (!suit || !rank)` 一次处理两种失败。

## 构建与运行

```bash
cmake -S . -B build && cmake --build build -j
./build/labs/lab01-types-and-structs/lab01_demo AS KH 2D
ctest --test-dir build -R lab01 --output-on-failure
```

预期 demo 输出：

```text
drew AS (Spades)
drew KH (Hearts)
drew 2D (Diamonds)
hand: AS KH 2D
total: 13
```

## 验收标准

- `ctest -R lab01` 全绿；
- `best_total()` 对 `A A A` 返回 13、对 `A A A 9` 返回 12；
- `parse_card("")`、`"AX"`、`"11S"`、`"ASD"` 都返回 `nullopt`；
- 代码在 `-Wall -Wextra -Wpedantic` 下无警告。

## 思考题

<details>
<summary>1. 为什么 <code>Card</code> 用 <code>struct</code> 而 <code>Hand</code> 用 <code>class</code>？</summary>

判断标准不是「数据多不多」，而是**是否存在必须始终成立的不变式**。
`Card` 的任意 `{rank, suit}` 组合都是合法的牌，公开成员不会让对象进入非法状态；
`Hand` 的点数是派生状态，如果外部能随意改牌数组，就可能出现「size 与内容不一致」这类问题，
所以把状态私有化、只暴露 `add/clear` 这类保持不变式的操作。
</details>

<details>
<summary>2. <code>enum class Rank</code> 的值为什么从 <code>Two = 2</code> 开始？</summary>

为了让 `static_cast<int>(rank)` 直接等于面值（2..10），省掉一张映射表；
同时给后续的 `Jack/Queen/King/Ace` 留出连续的 11..14。这是「让表示贴近语义」的小技巧。
</details>

<details>
<summary>3. 如果 <code>parse_card</code> 改成抛异常，调用方会付出什么代价？</summary>

异常适合「罕见且无法就地处理」的错误。解析用户输入是**预期内**的失败，
每张牌都 try/catch 会让正常路径变啰嗦，而且异常在热路径上有成本。
`std::optional` 把「可能没有值」写进类型系统，编译器强制调用方处理 `nullopt`。
</details>

<details>
<summary>4. <code>best_total()</code> 标了 <code>noexcept</code>，但如果 <code>cards_</code> 是空的呢？</summary>

空手牌总和为 0，不涉及任何可能抛出的操作（`vector` 的遍历不分配内存）。
`noexcept` 是对调用方的承诺，也是让 `std::vector<Hand>` 在扩容时优先选择移动而非拷贝的依据之一。
</details>
