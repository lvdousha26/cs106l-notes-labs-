# 10 · Functions & Lambdas

> 2026 Fall 第 10 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-10-LambdasAndFunctors.pdf)
> 一句话：lambda 是「带 `operator()` 的匿名类」的语法糖，捕获列表就是它的成员变量。

## 这一讲想解决什么问题

STL 算法需要「一段行为」作为参数：怎么比较、怎么筛选、怎么变换。C++ 有三种传递方式：
函数指针、函数对象、lambda。前两者要跑到别处定义，后者可以就地写、就地捕获上下文。
理解 lambda 的**脱糖结果**，你就能解释它的所有行为：为什么捕获的变量是拷贝、
为什么 `mutable` 存在、为什么返回 lambda 时不能按引用捕获。

## 可调用对象的谱系

```cpp
// 1. 函数指针：只能指向普通函数/静态函数，不能带状态
bool is_even(int x) { return x % 2 == 0; }
std::count_if(v.begin(), v.end(), is_even);

// 2. 函数对象：重载了 operator() 的类，可以带状态
struct GreaterThan {
  int threshold;
  bool operator()(int x) const { return x > threshold; }
};
std::count_if(v.begin(), v.end(), GreaterThan{10});

// 3. lambda：就地定义，自动捕获
int threshold = 10;
std::count_if(v.begin(), v.end(), [threshold](int x) { return x > threshold; });
```

三种东西在算法眼里是一样的：只要能 `f(x)`，就是可调用对象。

## lambda 的语法

```cpp
[capture](parameters) mutable -> return_type { body }
 ^          ^          ^        ^             ^
 捕获列表    参数       可选     可选返回类型    函数体
```

最小形式：

```cpp
auto add = [](int a, int b) { return a + b; };
```

编译器为它生成一个**独有的匿名类**：

```cpp
class __Lambda_1 {
 public:
  int operator()(int a, int b) const { return a + b; }
};
```

注意 `operator()` 默认是 `const` 的——这就是为什么修改捕获变量需要 `mutable`。

## 捕获列表

```cpp
int x = 1, y = 2;

[x, y]       { return x + y; }        // 按值捕获（拷贝）
[&x, &y]     { return x + y; }        // 按引用捕获
[=]          { return x + y; }        // 按值捕获所有用到的
[&]          { return x + y; }        // 按引用捕获所有用到的
[=, &y]      { return x + y; }        // 默认按值，y 按引用
[x = x + 1]  { return x; }            // 初始化捕获（C++14），可以起新名字/移动
[p = std::move(ptr)] { return p->value(); }   // 把 unique_ptr 移进闭包
[this]       { return member_; }      // 捕获 this 指针（成员函数里）
[*this]      { return member_; }      // 拷贝整个对象（C++17）
[]           { return 42; }           // 不捕获
```

### 按值捕获是快照

```cpp
int limit = 2;
auto below = [limit](int x) { return x < limit; };
limit = 100;
below(50);     // false：闭包里存的是 2，不是 100
```

### 按引用捕获是别名（可能悬垂）

```cpp
std::function<int()> make_bad() {
  int local = 42;
  return [&local] { return local; };   // 返回后 local 已销毁 -> UB
}

std::function<int()> make_good() {
  int local = 42;
  return [local] { return local; };    // 拷贝进闭包，安全
}
```

**返回 lambda 时，绝不能按引用捕获局部变量。** 这是 C++ 里最常见的 UB 之一，
而且往往「看起来能用」，直到开了优化或换了个编译器。

### `mutable`

```cpp
auto counter = [count = 0]() mutable { return count++; };
counter();   // 0
counter();   // 1
```

`mutable` 去掉闭包 `operator()` 的 `const`，允许修改按值捕获的成员。每个闭包对象有自己的状态，
所以两个 counter 互不影响。注意：如果闭包本身是 `const` 的（比如存进 `const` 变量），
即使 `mutable` 也不能调用修改版本。

## 泛型 lambda（C++14）

```cpp
auto twice = [](const auto& x) { return x + x; };
twice(2);                    // int
twice(std::string("ab"));    // std::string

// 等价于
struct Twice {
  template <typename T>
  auto operator()(const T& x) const { return x + x; }
};
```

C++20 起可以写显式模板参数：`[]<typename T>(T x) { ... }`。

## 立即调用的 lambda（IIFE）

```cpp
const int value = [&] {
  if (condition) return compute_a();
  return compute_b();
}();     // 注意结尾的 ()
```

用来把「复杂初始化」写成一个表达式，避免引入临时变量或辅助函数。
注意结尾的 `()` 别漏，否则你只是定义了一个 lambda 而没调用。

## 三种「函数参数」的取舍

```cpp
void f(std::function<bool(int)> pred);      // 类型擦除：能存任意可调用对象，有间接调用成本

template <typename Pred>
void g(Pred pred);                          // 模板：零开销，但每个 lambda 类型生成一份代码

void h(bool (*pred)(int));                  // 函数指针：只能接无捕获 lambda / 普通函数
```

| | `std::function` | 模板参数 | 函数指针 |
|---|-----------------|----------|----------|
| 接受捕获 lambda | ✅ | ✅ | ❌（无捕获才能转换） |
| 运行期开销 | 间接调用，可能堆分配 | 可内联，零开销 | 间接调用 |
| 代码体积 | 小 | 每个类型一份 | 小 |
| 可存入容器 | ✅ | ❌（类型不同） | ✅ |
| 跨编译单元接口 | ✅ | ❌（需头文件可见） | ✅ |

经验：**接口边界**（要存起来、要跨 ABI）用 `std::function`；**热路径**（排序比较器、
遍历变换）用模板参数。

## 常见用法

### 排序比较器

```cpp
std::sort(people.begin(), people.end(), [](const Person& a, const Person& b) {
  if (a.age != b.age) return a.age < b.age;
  return a.name < b.name;
});
```

必须是**严格弱序**：`comp(x, x) == false`，且传递。写成 `a.age >= b.age` 会让 `std::sort`
读到越界内存。

### 带状态的谓词

```cpp
int calls = 0;
auto pred = [&calls](int x) { ++calls; return x > 0; };
std::count_if(v.begin(), v.end(), pred);
std::cout << calls;   // 引用捕获，能看到副作用
```

### 组合

```cpp
auto is_even = [](int x) { return x % 2 == 0; };
auto square = [](int x) { return x * x; };

std::vector<int> out;
std::transform(v.begin(), v.end(), std::back_inserter(out),
               [&](int x) { return is_even(x) ? square(x) : x; });
```

## `std::bind` 已经过时

```cpp
using namespace std::placeholders;
auto f = std::bind(greet, "hello", _1);   // 老写法
auto f2 = [](const std::string& name) { return greet("hello", name); };   // 现代写法
```

lambda 更易读、支持重载、支持完美转发，而且编译器优化得更好。除非维护老代码，否则用 lambda。

## 陷阱

- 返回按引用捕获的 lambda → 悬垂。
- 在成员函数里用 `[=]` 会捕获 `this` 指针，对象销毁后调用闭包 → UB。用 `[*this]` 拷贝对象。
- 比较器写成 `>=` 或 `<=` → 违反严格弱序 → `sort` UB。
- `mutable` lambda 不能赋给 `std::function` 的 const 版本？——实际上可以，但每次调用的是
  同一份状态，容易产生「计数器不按预期清零」的 bug。
- 捕获列表里 `[x = x]` 是初始化捕获，右侧的 `x` 是外层变量，左侧是新成员；写反了会编译错误。
- 在 lambda 里 `return` 类型不一致（一条返回 `int`、一条返回 `double`）→ 推导失败，要显式写 `-> double`。

## 自测题

<details>
<summary>1. lambda 捕获的变量存在哪里？</summary>

存在闭包对象的成员里。编译器的脱糖结果是一个类，捕获列表就是它的数据成员，
按值捕获是拷贝构造成员，按引用捕获是引用成员。所以闭包的大小取决于捕获了什么。
</details>

<details>
<summary>2. 为什么无捕获的 lambda 能转换成函数指针？</summary>

无捕获 lambda 的闭包类型是**空类**，没有状态，它的 `operator()` 等价于一个普通函数。
标准规定这种 lambda 有一个到函数指针的转换运算符，所以能传给 C API（如 `qsort` 的比较函数）。
</details>

<details>
<summary>3. <code>[=]</code> 在成员函数里捕获了什么？</summary>

捕获了 `this` 指针（按值），不是整个对象。所以 lambda 内部访问 `member_` 实际是
`this->member_`，对象销毁后闭包悬垂。C++17 的 `[*this]` 才是拷贝整个对象。
</details>

<details>
<summary>4. <code>std::function</code> 一定比模板慢吗？</summary>

不一定，但通常有额外成本：一次间接调用（难以内联），捕获数据较大时一次堆分配。
在热路径、每次调用都发生的场景（比较器）差异明显；在冷路径（事件回调、启动时注册）
可以忽略。选择依据是「是否需要类型擦除」，而不是「绝对性能」。
</details>

<details>
<summary>5. 为什么排序比较器不能写 <code>&lt;=</code>？</summary>

严格弱序要求 `comp(x, x) == false`。`<=` 对自身返回 true，违反 irreflexivity，
`std::sort` 的哨兵逻辑会失效，可能越界读写。正确写法是先排除相等：
`if (a.key != b.key) return a.key < b.key; return a.id < b.id;`。
</details>

## 延伸

- [cppreference: Lambda expressions](https://en.cppreference.com/w/cpp/language/lambda)
- [cppreference: std::function](https://en.cppreference.com/w/cpp/utility/functional/function)
- 配套实验：[lab07 · 函数与 Lambda](../labs/lab07-functions-and-lambdas)
