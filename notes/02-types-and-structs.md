# 02 · Types & Structs

> 2026 Fall 第 2 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-02-TypesAndStructs.pdf)
> 一句话：C++ 的类型系统不是「给变量贴标签」，而是「让编译器替你检查语义」。

## 这一讲想解决什么问题

弱类型语言里，`"5" + 3` 能跑出一个结果，错误在运行时才暴露。C++ 的选择是：
**把尽可能多的错误提前到编译期**。要做到这点，你需要知道：

1. 类型到底规定了什么（大小、对齐、取值范围、可执行的操作）；
2. 什么时候发生隐式转换，什么时候它会咬你；
3. 如何用 `struct` / `enum class` 把「一堆散装变量」变成「一个有含义的类型」。

## 基本类型：标准只保证下限

| 类型 | 常见大小 | 标准保证 |
|------|----------|----------|
| `char` | 1 字节 | 至少 8 位；是否有符号由实现决定 |
| `short` | 2 | ≥ 16 位 |
| `int` | 4 | ≥ 16 位 |
| `long` | 4（Win）/ 8（Linux/macOS） | ≥ 32 位 |
| `long long` | 8 | ≥ 64 位 |
| `float` / `double` | 4 / 8 | IEEE-754（通常） |
| `bool` | 1 | `true` / `false` |
| `std::size_t` | 与指针同宽 | 无符号，表示大小/下标 |
| `std::ptrdiff_t` | 与指针同宽 | 有符号，表示差值 |

想要精确宽度就用 `<cstdint>`：

```cpp
#include <cstdint>
std::int32_t a = 42;        // 恰好 32 位有符号
std::uint64_t b = 1ULL << 63;
```

### 有符号 / 无符号：混用是 bug 温床

```cpp
std::vector<int> v{1, 2, 3};
for (int i = 0; i < v.size(); ++i) { ... }   // 有符号/无符号比较，i 会被转成无符号
for (std::size_t i = 0; i < v.size(); ++i) { ... }   // 正确
```

更糟的是回绕：

```cpp
for (unsigned i = 5; i >= 0; --i) { ... }   // 死循环：i 永远 >= 0
```

无符号运算不会溢出成负数，而是按 2^n 回绕。**有符号溢出是 UB**（不是「变成负数」），
所以 `int` 的溢出在优化下可能被编译器假设「不会发生」，产生更奇怪的行为。

### 字面量

```cpp
42          // int
42u         // unsigned int
42L         // long
42ULL       // unsigned long long
3.14        // double
3.14f       // float
'A'         // char
"abc"       // const char[4]（含 '\0'）
0x2A        // 十六进制
0b101010    // 二进制（C++14）
1'000'000   // 数字分隔符（C++14）
```

`auto x = 3.14;` 得到 `double`，不是 `float`；`auto c = 'A';` 得到 `char`。

## `auto` 与 `decltype`

```cpp
int i = 0;
const int ci = 0;
int& ri = i;

auto a = i;      // int（顶层 const/引用被丢弃）
auto b = ci;     // int（const 被丢弃）
auto c = ri;     // int（引用被丢弃，发生拷贝）
auto& d = ri;    // int&（显式加 & 才保留引用）
const auto& e = ci;  // const int&

decltype(i)  x1;  // int
decltype(ci) x2;  // const int
decltype(ri) x3 = i;  // int&（decltype 保留引用和 const）
decltype((i)) x4 = i; // int&（加括号得到 lvalue 表达式）
```

记忆法：**`auto` 像按值传参，`decltype` 像照抄表达式的类型**。

## `const` 与 `constexpr`

```cpp
const int n = 10;          // 运行期常量（可能是编译期，取决于初始化器）
constexpr int m = 10;      // 一定是编译期常量
constexpr int square(int x) { return x * x; }   // 可以在编译期求值

int arr[square(3)];        // 合法：9 是编译期常量
```

`const` 是**承诺不修改**（接口契约），`constexpr` 是**要求在编译期可求值**（更强的约束）。
函数参数上加 `const` 只影响函数体内能否修改副本；加在成员函数后面才是「不修改对象」。

## `struct`：把相关的值绑在一起

```cpp
struct Point {
  double x = 0.0;
  double y = 0.0;
};

Point p{1.0, 2.0};                 // 聚合初始化
Point q = {.x = 1.0, .y = 2.0};    // 指定初始化器（C++20）
auto [x, y] = p;                   // 结构化绑定
```

聚合（aggregate）的条件：没有用户声明的构造函数、没有私有/受保护的非静态成员、
没有虚函数、没有基类。聚合可以直接 `{...}` 初始化，字段按声明顺序对应。

```cpp
struct Card { Rank rank; Suit suit; };
bool operator==(const Card& a, const Card& b) = default;  // 成员逐一比较
```

### 什么时候用 `struct`，什么时候用 `class`

不是「字段多少」的区别，而是**是否存在不变式**：

- `struct Point`：任意 `{x, y}` 都合法，公开数据成员没有风险；
- `class Hand`：总点数由牌推导，若外部能乱改数组就会出现不一致 → 私有 + 成员函数。

C++ 里 `struct` 和 `class` 唯一的语言差别是**默认访问权限**（public vs private）。
惯例是：纯数据用 `struct`，有行为的抽象用 `class`。

## `enum` 与 `enum class`

```cpp
enum Color { Red, Green, Blue };            // 老式：枚举值泄漏到外层作用域
enum class Suit { Clubs, Diamonds, Hearts, Spades };  // 强类型：必须写 Suit::Hearts

int x = Red;              // 合法：隐式转 int
// int y = Suit::Hearts;  // 错误：不隐式转换
int z = static_cast<int>(Suit::Hearts);     // 显式转换
```

`enum class` 的三个好处：

1. 名字有作用域，不与其他枚举冲突；
2. 不隐式转 `int`，避免 `if (suit == 3)` 这种魔法数字；
3. 可以指定底层类型：`enum class Flag : std::uint8_t { ... };`。

```cpp
// 位标志（需要显式重载位运算）
enum class Permission : unsigned { Read = 1u << 0, Write = 1u << 1, Exec = 1u << 2 };
constexpr Permission operator|(Permission a, Permission b) {
  return static_cast<Permission>(static_cast<unsigned>(a) | static_cast<unsigned>(b));
}
```

## 类型别名

```cpp
using IntVec = std::vector<int>;          // 推荐
typedef std::vector<int> IntVec2;         // 老写法

template <typename T>
using Matrix = std::vector<std::vector<T>>;   // 别名模板（typedef 做不到）
```

## 四种类型转换

| 转换 | 用途 | 风险 |
|------|------|------|
| `static_cast<T>(x)` | 相关类型间转换（数值、上行/下行转换、`void*`） | 下行转换不做运行时检查 |
| `dynamic_cast<T>(x)` | 多态类型的运行时检查转换 | 需要 RTTI，有开销 |
| `const_cast<T>(x)` | 去掉/加上 `const` | 修改真正的 const 对象是 UB |
| `reinterpret_cast<T>(x)` | 按位重新解释 | 几乎总是 UB 或实现定义 |

```cpp
double d = 3.9;
int i = static_cast<int>(d);            // 3（截断）
int j = (int)d;                         // C 风格：可能悄悄变成 reinterpret_cast
```

**避免 C 风格转换**：它会在 `static_cast` / `const_cast` / `reinterpret_cast` 里挑一个能编译的，
你无法从代码看出实际发生了哪种。搜索代码时 `static_cast` 也比 `(T)` 容易得多。

## 布局：`sizeof` 与对齐

```cpp
struct A { char c; int i; };       // sizeof = 8（3 字节填充）
struct B { int i; char c; };       // sizeof = 8（尾部填充）
struct C { char a; char b; int i; };  // sizeof = 8
```

对齐规则：每个成员的偏移是其对齐值的整数倍；结构体总大小是其最大对齐值的整数倍。
所以**把大的成员放前面**通常更省空间。`alignof(T)` 查询对齐，`std::byte` 表示原始字节。

```cpp
static_assert(sizeof(A) == 8);
static_assert(alignof(double) == 8);   // 常见平台上
```

这也是为什么「把 `struct` 直接 `memcpy` 到文件再读回来」不可移植：填充字节的内容未定义。

![结构体填充与对齐](../docs/diagrams/object-layout.svg)

> 三种写法的成员完全相同，`sizeof` 也都是 8——差别只在填充的位置。这也是为什么「把结构体整体
> `memcpy` 到文件再读回来」不可移植：填充字节的内容是未指定的。

## 陷阱

- `char` 的符号性由实现决定；处理字节用 `unsigned char` 或 `std::uint8_t`。
- `std::vector<char>` 不保证是 C 字符串；`c_str()` 只在 `std::string` 上有。
- `sizeof` 作用于数组得到总字节数，但数组传参后退化成指针，`sizeof` 变成指针大小。
- `enum` 的底层类型由编译器选，跨编译器/跨版本的 ABI 可能不同；需要稳定就用 `enum class : T`。
- 用 `reinterpret_cast` 做「类型双关」违反严格别名规则（strict aliasing），开 `-O2` 后可能出错。

## 自测题

<details>
<summary>1. <code>std::vector&lt;int&gt; v; for (int i = 0; i &lt; v.size(); ++i)</code> 有什么问题？</summary>

`v.size()` 是 `std::size_t`（无符号），比较时 `i` 被转换成无符号。若 `i` 为负（比如循环写错方向），
它会变成一个巨大的正数，循环条件意外成立。用 `std::size_t` 或 C++20 的 `std::ssize(v)`。
</details>

<details>
<summary>2. <code>struct</code> 和 <code>class</code> 的区别是什么？</summary>

语言层面只有默认访问权限不同（`struct` 默认 public，`class` 默认 private），
默认继承方式也不同。工程惯例：纯数据聚合用 `struct`，需要维护不变式的抽象用 `class`。
</details>

<details>
<summary>3. 为什么 <code>enum class</code> 比 <code>enum</code> 安全？</summary>

它不隐式转换到整数，枚举值有作用域，且可以指定底层类型。这让「传错枚举」「和整数比较」
这类错误在编译期就被拦住，而不是变成运行时的神秘分支。
</details>

<details>
<summary>4. <code>auto x = expr;</code> 什么时候会给你意外结果？</summary>

当 `expr` 是引用或带 `const` 时，`auto` 会丢掉引用和顶层 `const`，并**拷贝**一份。
代理类型（如 `std::vector<bool>::reference`）也会被 `auto` 保留成代理对象，
在容器销毁后悬垂——这时要写 `bool x = v[0];` 或 `auto&&`。
</details>

<details>
<summary>5. 为什么 <code>sizeof(A)</code> 不等于成员大小之和？</summary>

为了让每个成员都满足对齐要求，编译器会插入填充字节；结构体整体大小也会向上取整到最大对齐值，
这样数组里每个元素的成员都能正确对齐。
</details>

## 延伸

- [cppreference: Fundamental types](https://en.cppreference.com/w/cpp/language/types)
- [cppreference: Objects and alignment](https://en.cppreference.com/w/cpp/language/object)
- 配套实验：[lab01 · 类型、结构体与值语义](../labs/lab01-types-and-structs)
