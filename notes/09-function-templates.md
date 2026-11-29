# 09 · Function Templates

> 2026 Fall 第 9 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-09-FunctionTemplates.pdf)
> 一句话：函数模板是「类型安全的宏」，推导规则决定了它能多通用、也决定了报错有多难读。

## 这一讲想解决什么问题

`max(int, int)`、`max(double, double)`、`max(std::string, std::string)` 逻辑一样。
函数模板让编译器按实参类型生成对应版本。但要写好模板，必须知道：

1. 模板参数是怎么从实参推导出来的（尤其是引用、数组、`const`）；
2. 什么时候需要显式指定模板参数；
3. 重载决议如何在「模板」和「非模板」之间选；
4. 如何用 `if constexpr` / concepts 约束模板，让错误更早、更清楚。

## 基本形态

```cpp
template <typename T>
T max_of(const T& a, const T& b) {
  return a < b ? b : a;
}

max_of(3, 7);              // T = int
max_of(3.0, 7.0);          // T = double
max_of(std::string("a"), std::string("b"));   // T = std::string
// max_of(3, 7.0);         // 错误：T 同时被推导为 int 和 double
max_of<double>(3, 7.0);    // 显式指定，3 被转换成 double
```

最后一行说明：**模板参数推导不考虑隐式转换**。`int` 和 `double` 推导出矛盾的 `T`，
只能显式指定一个再让另一个转换。

## 推导规则

### 按值传参：丢弃引用与顶层 `const`

```cpp
template <typename T> void by_value(T x);

const int ci = 1;
int& ri = i;
by_value(ci);      // T = int
by_value(ri);      // T = int（拷贝一份）
int arr[3];
by_value(arr);     // T = int*（数组退化成指针）
```

### 引用传参：保留 `const`，数组不退化成指针

```cpp
template <typename T> void by_ref(T& x);
template <typename T> void by_cref(const T& x);

const int ci = 1;
by_ref(ci);        // T = const int
by_cref(ci);       // T = int（const 已经在参数类型里了）

int arr[3];
by_ref(arr);       // T = int[3]（保留数组类型！）
```

`T&` 版本能推导出数组的完整类型，所以 `sizeof(arr)` 在函数里仍然正确——这是模板比
「数组退化成指针」更强的地方。`std::size` / `std::begin` 就是这么工作的。

### 转发引用与引用折叠

```cpp
template <typename T> void f(T&& x);   // 不是右值引用，是「转发引用」

int i = 1;
f(i);        // 实参是 lvalue -> T = int&，参数类型 int&（折叠后）
f(42);       // 实参是 rvalue -> T = int，参数类型 int&&
```

引用折叠规则：`& &` → `&`，`& &&` → `&`，`&& &` → `&`，`&& &&` → `&&`。
只有「万能引用 + 实参是左值」才会把 `T` 推导成 `T&`。

要原样转发给下一层函数，必须用 `std::forward<T>(x)`，否则右值会退化成左值：

```cpp
template <typename T>
void wrapper(T&& x) {
  target(std::forward<T>(x));   // 保持值类别
}
```

## 可变参数模板与折叠表达式

```cpp
template <typename... Ts>
void print_all(const Ts&... args) {
  ((std::cout << args << ' '), ...);   // C++17 折叠表达式
}

print_all(1, "two", 3.0);   // 1 two 3
```

```cpp
template <typename... Ts>
auto sum(Ts... values) {
  return (values + ... + 0);   // 一元右折叠，空包时结果为 0
}
```

`sizeof...(Ts)` 得到参数个数。可变参数模板是 `std::tuple`、`std::format`、
`emplace_back` 的底层机制。

## `if constexpr`（C++17）

模板里不能直接写 `if (std::is_integral_v<T>)`——两个分支都会被实例化，
对不支持的 T 会编译失败。用 `if constexpr` 让编译器丢弃不满足条件的分支：

```cpp
template <typename T>
std::string describe(const T& value) {
  if constexpr (std::is_arithmetic_v<T>) {
    return "number: " + std::to_string(value);
  } else if constexpr (std::is_same_v<T, std::string>) {
    return "text: " + value;
  } else {
    return "unknown";
  }
}
```

被丢弃的分支仍然要**语法正确**，但不要求对当前 `T` 可实例化。

## Concepts（C++20）

约束模板参数，让错误发生在调用点而不是模板深处：

```cpp
#include <concepts>

template <typename T>
concept Addable = requires(T a, T b) { a + b; };

template <Addable T>
T add(T a, T b) { return a + b; }

// 等价写法
template <typename T>
  requires Addable<T>
T add(T a, T b) { return a + b; }

// 简写形式
void print(const std::ranges::range auto& container);
```

`requires` 表达式可以描述「需要哪些操作合法」：

```cpp
template <typename T>
concept Comparable = requires(const T& a, const T& b) {
  { a < b } -> std::convertible_to<bool>;
  { a == b } -> std::convertible_to<bool>;
};
```

concepts 的报错形如「T 不满足 Addable：`a + b` 不合法」，比 SFINAE 时代的
「no matching function, candidate template ignored」清晰得多。

## 重载决议：模板 vs 非模板

```cpp
void show(int x) { std::cout << "non-template\n"; }

template <typename T>
void show(T x) { std::cout << "template\n"; }

show(42);      // non-template 优先
show(3.14);    // 只有模板能匹配
```

规则：**其他条件相同时，非模板优先**；两个模板都匹配时，**更特化**的优先。

```cpp
template <typename T> void f(T);        // 1
template <typename T> void f(T*);       // 2（更特化）
int* p = nullptr;
f(p);          // 选 2
```

如果想让模板胜出，可以显式指定：`show<int>(42)`。

## 非类型模板参数

```cpp
template <typename T, std::size_t N>
class Array { T data_[N]; };

template <int N>
constexpr int factorial() { return N <= 1 ? 1 : N * factorial<N - 1>(); }

static_assert(factorial<5>() == 120);
```

非类型参数必须是编译期常量（整型、枚举、指针、引用，C++20 起还包括部分字面量类型）。
`std::array<T, N>`、`std::bitset<N>` 都靠它把大小写进类型。

## ADL（参数依赖查找）

```cpp
namespace my {
  struct Point { int x, y; };
  void swap(Point& a, Point& b) noexcept { std::swap(a.x, b.x); std::swap(a.y, b.y); }
}

my::Point p1, p2;
swap(p1, p2);          // 不需要写 my::swap：ADL 根据实参类型找到 my::swap
```

函数模板里写 `swap(a, b)` 而不是 `std::swap(a, b)`，可以让自定义类型的 `swap` 被找到——
这是「定制点」（customization point）惯用法。但要注意二义性：如果 `my::swap` 和
`std::swap` 都能匹配，可能报错。C++20 的 `std::ranges::swap` 用 concept 做了更好的约束。

## 陷阱

- 模板定义必须在头文件（或用显式实例化），否则链接错误。
- 模板不做隐式转换：`max_of(3, 7.0)` 推导失败，需要 `max_of<double>(3, 7.0)`。
- `T&&` 在模板里是转发引用，不是右值引用；只有 `T` 被推导时才是。
- 忘记 `std::forward`：右值在 wrapper 里变成左值，下游收到的是拷贝而不是移动。
- `if constexpr` 丢弃的分支仍要语法正确，别在里面写随意的代码。
- 两个模板都匹配时可能二义性；用 concepts 或 `std::enable_if` 约束其中一个。
- 模板 + ADL 可能拉到意料之外的函数（比如 `std::clamp`），命名时避开标准库常见名。

## 自测题

<details>
<summary>1. <code>template &lt;typename T&gt; void f(T&& x)</code> 传 <code>int</code> 变量时 <code>T</code> 是什么？</summary>

`T = int&`。实参是左值，`T&&` 发生引用折叠：`int& &&` → `int&`。这就是转发引用的工作方式：
左值得到 `T&`，右值得到 `T`（参数为 `T&&`）。
</details>

<details>
<summary>2. 为什么 <code>max_of(3, 7.0)</code> 编译不过？</summary>

模板推导要求同一个 `T` 同时等于 `int` 和 `double`，矛盾。模板推导阶段不做算术转换
（那会带来意外的精度损失和重载歧义）。解决：`max_of<double>(3, 7.0)`，或写两个参数类型
`template <typename A, typename B>` 再自己处理。
</details>

<details>
<summary>3. <code>if constexpr</code> 和普通 <code>if</code> 的区别？</summary>

普通 `if` 的两个分支都会被编译（只是运行期选一个），不满足类型要求的分支会报错；
`if constexpr` 在编译期丢弃不满足条件的分支，只要语法合法即可，不要求对当前类型可实例化。
</details>

<details>
<summary>4. concepts 相比 SFINAE 解决了什么问题？</summary>

三件事：(a) 错误信息直指「不满足哪个约束」，而不是几百行候选失败；(b) 约束写在接口上，
读者一眼看出要求；(c) 重载可以用「更满足约束」来排序，语义更清晰。SFINAE 仍然存在于
老代码和某些库技巧中。
</details>

<details>
<summary>5. 为什么模板代码会让二进制变大？</summary>

每个不同的模板实参组合都会生成一份独立代码。`max_of<int>`、`max_of<double>`、
`max_of<std::string>` 是三份机器码。这是「零开销」的代价：没有运行期分派，
但编译时间和体积随实例化数量增长。
</details>

## 延伸

- [cppreference: Function templates](https://en.cppreference.com/w/cpp/language/function_template)
- [cppreference: Constraints and concepts](https://en.cppreference.com/w/cpp/language/constraints)
- 配套实验：[lab06 · 类模板](../labs/lab06-class-templates)
