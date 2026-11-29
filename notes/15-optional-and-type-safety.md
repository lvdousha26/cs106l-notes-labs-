# 15 · `std::optional` & Type Safety

> 2026 Fall 第 15 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-15-Optional&TypeSafety.pdf)
> 一句话：把「可能没有值」写进类型，比用 `-1`、空字符串或 `nullptr` 当哨兵安全得多。

## 这一讲想解决什么问题

C 风格的 API 用哨兵值表示失败：`find` 返回 `-1`，`atoi` 出错返回 `0`，
「没有结果」用空字符串。问题是：**调用方无法从类型上知道需要检查**，而且哨兵值可能
和合法值撞车（`atoi("abc")` 和 `atoi("0")` 都返回 0）。

`std::optional<T>` 把「有值 / 无值」变成一个显式的类型状态，编译器逼你处理两种情况。

## 哨兵值的问题

```cpp
int index_of(const std::vector<int>& v, int target) {
  for (std::size_t i = 0; i < v.size(); ++i)
    if (v[i] == target) return static_cast<int>(i);
  return -1;                       // 哨兵：调用方可能忘记检查
}

int i = index_of(v, 42);
v[i];                              // 如果没找到：v[-1]，UB
```

换 `optional`：

```cpp
std::optional<std::size_t> index_of(const std::vector<int>& v, int target) {
  for (std::size_t i = 0; i < v.size(); ++i)
    if (v[i] == target) return i;
  return std::nullopt;
}

if (auto i = index_of(v, 42)) v[*i];   // 忘记检查就编译不过（*i 需要 optional）
```

`optional` 并不是万能的：它不告诉你**为什么**失败。需要错误信息时用 `expected<T, E>`
（C++23）或抛异常。

## 基本用法

```cpp
#include <optional>

std::optional<int> to_int(std::string_view text) {
  int value = 0;
  const auto [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
  if (ec != std::errc{} || ptr != text.data() + text.size()) return std::nullopt;
  return value;                    // 隐式构造成 optional<int>
}

std::optional<int> maybe = to_int("42");

if (maybe) { /* 有值 */ }
if (maybe.has_value()) { /* 同上 */ }
int a = maybe.value();             // 无值时抛 std::bad_optional_access
int b = maybe.value_or(0);         // 无值时返回默认值
int c = *maybe;                    // 无值时 UB（不检查）
maybe.reset();                     // 变回空
maybe.emplace(7);                  // 就地构造
```

| 操作 | 空值时 |
|------|--------|
| `has_value()` / `operator bool` | `false` |
| `value()` | 抛 `bad_optional_access` |
| `value_or(x)` | 返回 `x` |
| `*opt` / `opt->` | **UB** |
| `reset()` | 保持空 |
| 比较 `opt == std::nullopt` | `true` |

`operator*` 不检查，和 `vector::operator[]` 一样是「快路径」。不确定时用 `value()` 或先判断。

## `optional` 的实现与成本

```cpp
template <typename T>
class optional {
  alignas(T) unsigned char storage_[sizeof(T)];   // 内联存储，不分配堆内存
  bool engaged_ = false;
};
```

- 大小通常是 `sizeof(T) + 1`（对齐后可能更多），**没有堆分配**；
- 因此不适合存超大对象（比如 `optional<std::array<double, 1000>>` 会撑爆栈）；
- 也不适合「可能失败 + 需要错误信息」的场景。

```cpp
static_assert(sizeof(std::optional<int>) <= 8);      // 常见实现
static_assert(sizeof(std::optional<char>) == 2);
```

## `optional` 与指针

| | `optional<T>` | `T*` |
|---|---------------|------|
| 表达「可能没有」 | ✅ | ✅（但 nullptr 也可能表示别的意思） |
| 需要所有权管理 | 不需要（值内联） | 需要（谁 new/delete？） |
| 空值开销 | 一个 bool | 一个指针（可能 8 字节） |
| 适用于大对象 | ❌（栈上内联） | ✅（堆上） |
| 适用于多态 | ❌（值语义） | ✅ |

`optional<T&>` 是**不允许**的（C++ 标准明确禁止），因为引用不可重新绑定、无法表示「空」。
需要「可能为空的引用」时用 `T*` 或 `std::reference_wrapper<T>` 的 optional。

## 单子操作（C++23）

```cpp
std::optional<int> parse(std::string_view s) { ... }
std::optional<int> half(int x) { return x % 2 == 0 ? std::optional<int>(x / 2) : std::nullopt; }

auto result = parse("8").and_then(half).transform([](int x) { return x * 10; });
// 8 -> 4 -> 40；任何一步为空，整体为空
```

| 操作 | 作用 |
|------|------|
| `transform(f)` | 有值时把值映射成新值（f 返回普通值） |
| `and_then(f)` | 有值时调用返回 `optional` 的函数，自动扁平化 |
| `or_else(f)` | 空值时调用 f 生成替代值 |

这让「一连串可能失败的操作」可以链式书写，不必层层 `if`。

## 更广的类型安全

### 强类型：不要让 `int` 表示一切

```cpp
struct UserId { int value; };
struct OrderId { int value; };

void cancel(UserId);      // 传 OrderId 会编译错误
```

`enum class` 也是同一个思路：用类型区分语义，让「传错参数」变成编译错误。
不需要运行时开销（`struct` 包一个 int，优化后就是 int）。

### `std::variant`：类型安全的 union

```cpp
using Value = std::variant<int, double, std::string>;
Value v = 42;
v = "hello";                        // 改变「当前类型」
std::get<std::string>(v);           // 类型不对抛 bad_variant_access
std::holds_alternative<int>(v);

std::visit([](const auto& x) { std::cout << x; }, v);   // 对所有可能类型分派
```

`variant` 适合「有限个互斥类型」的场景（JSON 值、AST 节点）。它比继承 + 虚函数更值语义，
但类型集合必须编译期已知。

### `std::expected<T, E>`（C++23）

```cpp
std::expected<int, std::string> parse(std::string_view s) {
  if (s.empty()) return std::unexpected("empty input");
  return 42;
}

if (auto r = parse(input)) use(*r);
else std::cerr << r.error();
```

适合「需要错误原因、但不想用异常」的场景（解析器、系统调用封装、性能敏感的库）。

### 让非法状态不可表示

```cpp
// 差：任何组合都能构造，靠运行时检查
struct Event { int type; int key; std::string text; };

// 好：类型上就限定住
struct KeyPress { int key; };
struct TextInput { std::string text; };
using Event = std::variant<KeyPress, TextInput>;
```

这是类型安全的核心思想：**不要用注释和文档来约束，用类型来约束**。

## 陷阱

- `optional<bool>` 有三态（空 / true / false），判断 `if (opt)` 得到的是「有没有值」，
  不是「值是否为 true」。要读值写 `if (opt.value_or(false))`。
- 把 `optional<T>` 和 `nullptr` 比较：编译不过（`optional` 只和 `nullopt` 比较）。
- 对空 `optional` 解引用：UB，和空指针一样。
- `optional<T>` 要求 `T` 可析构；存引用请用 `T*`。
- `optional` 不提供错误信息，别拿它替代异常处理所有失败。
- 大对象放进 `optional` 会导致栈溢出，改用 `unique_ptr`。
- `value_or(default)` 会**无条件构造** default 实参（即使有值），大对象时注意。

## 自测题

<details>
<summary>1. <code>optional&lt;int&gt;</code> 在内存里占多大？为什么？</summary>

常见实现是 8 字节（4 字节 int + 1 字节标志 + 对齐填充）。值内联存储在 `optional` 对象内部，
没有堆分配。这是它与 `unique_ptr<int>`（一次堆分配 + 8 字节指针）的本质区别。
</details>

<details>
<summary>2. 什么时候该用 <code>optional</code>，什么时候该抛异常？</summary>

`optional` 用于「失败是预期内的、调用方通常能就地处理」的情况（查找、解析用户输入、缓存未命中）。
异常用于「罕见且无法就地处理」的故障（文件损坏、内存耗尽、违反前置条件）。
判据：失败是否属于正常控制流。
</details>

<details>
<summary>3. 为什么不允许 <code>optional&lt;T&amp;&gt;</code>？</summary>

引用必须绑定到对象且不可重新绑定，无法表示「空」。`optional<T&>` 的赋值语义也会很怪
（赋值是改引用还是改被引用对象？）。需要「可能为空的引用」用 `T*`，它天然可空。
</details>

<details>
<summary>4. <code>opt.value_or(heavy_object)</code> 有什么问题？</summary>

`value_or` 的参数按值传递，`heavy_object` 会在调用前**无条件构造**（即使 `opt` 有值），
造成一次浪费的构造/析构。大对象场景应先判断 `has_value()`，或者用 `opt ? *opt : make_heavy()`。
</details>

<details>
<summary>5. <code>variant</code> 和继承 + 虚函数怎么选？</summary>

类型集合**封闭**（编译期已知，如 AST 节点、JSON 值）→ `variant` + `visit`，值语义、无堆分配、
容易拷贝。类型集合**开放**（库作者无法预知用户会派生什么）→ 继承 + 虚函数。
`variant` 的缺点是每加一个类型，所有 `visit` 都要重编译。
</details>

## 延伸

- [cppreference: std::optional](https://en.cppreference.com/w/cpp/utility/optional)
- [cppreference: std::variant](https://en.cppreference.com/w/cpp/utility/variant)
- [cppreference: std::expected](https://en.cppreference.com/w/cpp/utility/expected)
- 配套实验：[lab09 · optional、RAII 与智能指针](../labs/lab09-optional-raii-smart-pointers)
