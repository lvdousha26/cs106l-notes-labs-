# 03 · Initialization & References

> 2026 Fall 第 3 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-03-InitRef.pdf)
> 一句话：C++ 的初始化规则是历史包袱最重的地方；引用则是「别名」，不是指针。

## 这一讲想解决什么问题

「变量怎么初始化」看似琐碎，但它决定了三件事：对象是否被正确构造、是否发生意外窄化、
以及你是否踩到 C++ 最著名的语法歧义（most vexing parse）。引用则决定了函数如何传参、
如何避免拷贝、以及临时对象的生命周期。

## 五种初始化

```cpp
int a;          // default-init：局部变量 -> 不确定值（危险）
int b = 42;     // copy-init
int c(42);      // direct-init
int d{42};      // list-init / brace-init（C++11，推荐）
int e{};        // value-init：0
```

### 为什么推荐 `{}`

```cpp
int x = 3.9;    // 编译通过（可能只有 warning），x == 3
int y{3.9};     // 编译错误：narrowing conversion
```

列表初始化禁止窄化：`double -> int`、`long long -> int`、`int -> char` 等会被拒绝（除非是常量且能精确表示）。
它还能避免 most vexing parse：

```cpp
Widget w1(10);   // 调用构造函数，传 10
Widget w2();     // 声明了一个返回 Widget 的函数！不是对象
Widget w3{};     // 明确：默认构造
```

### 空 `{}` 与 `()` 的差别

```cpp
std::vector<int> a(3);    // 3 个元素，值为 0
std::vector<int> b{3};    // 1 个元素，值为 3
std::vector<int> c{};     // 空
std::vector<int> d(3, 7); // 3 个 7
std::vector<int> e{3, 7}; // 2 个元素：3 和 7
```

规则：**只要存在 `initializer_list` 构造函数，`{...}` 就优先选它**——即使参数个数不匹配
（此时可能编译失败，而不是退回到其他构造函数）。

```cpp
struct S {
  S(int, int) { std::cout << "two ints\n"; }
  S(std::initializer_list<int>) { std::cout << "init list\n"; }
};
S s1(1, 2);   // two ints
S s2{1, 2};   // init list
S s3{1};      // init list（1 个元素）
```

## 成员初始化

```cpp
class Widget {
 public:
  Widget(int id, std::string name)
      : id_(id), name_(std::move(name)), cache_(1024) {}   // 初始化列表

 private:
  int id_;
  std::string name_;
  std::vector<int> cache_;
  const int version_ = 1;      // 默认成员初始化器
  int& ref_;                   // 引用成员必须在初始化列表里绑定
};
```

### 初始化顺序 = 声明顺序

```cpp
class Bad {
 public:
  Bad(int n) : b_(n), a_(b_ + 1) {}   // 实际先初始化 a_（声明在前），此时 b_ 未初始化
 private:
  int a_;
  int b_;
};
```

编译器可能给 `-Wreorder` 警告，但不会阻止你。**初始化列表的顺序应当与声明顺序一致**，
并且尽量让后面的成员不依赖前面的成员。

### 为什么用初始化列表而不是在函数体里赋值

- 成员在进入构造函数体之前已经构造完毕；在体内赋值是「先默认构造，再赋值」，多一次开销；
- `const` 成员、引用成员、没有默认构造函数的成员**只能**在初始化列表里初始化；
- 对类类型成员，初始化列表直接构造，体内赋值可能触发一次额外的拷贝/移动。

## 引用

引用是已存在对象的**别名**：

```cpp
int value = 10;
int& ref = value;      // ref 与 value 是同一个对象
ref = 20;              // value 也变成 20
std::cout << &ref;     // 打印的是 value 的地址

int other = 30;
ref = other;           // 赋值！value 变成 30，ref 仍然绑定 value（引用不能改绑）
```

| | 引用 | 指针 |
|---|------|------|
| 能否为空 | 不能（合法程序中必须绑定对象） | 可以 `nullptr` |
| 能否改绑 | 不能 | 可以 |
| 语法 | 像普通变量 | 需要 `*` / `&` |
| 内存占用 | 通常无（编译期别名） | 一个地址 |
| 算术 | 不支持 | 支持 |

### 引用参数

```cpp
void scale(std::vector<int>& values, int factor);        // 输入 + 输出，可修改调用方对象
void print(const std::vector<int>& values);              // 只读，避免拷贝
void fill(std::vector<int>& out);                        // 纯输出参数
```

经验：

- 小对象（`int`、`double`、指针）按值传；
- 大对象只读传 `const T&`；
- 需要修改调用方对象传 `T&`；
- 「可能没有」传 `T*` 或 `std::optional<T>`。

### `const T&` 与临时对象

```cpp
const std::string& name = std::string("temporary");   // 生命周期延长到 name 结束
std::cout << name;   // 安全

const std::string& bad() {
  return std::string("local");   // 返回引用指向已销毁的临时对象 -> 悬垂
}
```

生命周期延长的准确规则是：**引用绑定到临时对象（或临时对象的子对象）时，完整对象的生命周期
延长到引用的生命周期结束**。下面三种情况**不在**延长范围内，必须自己保证存活：

```cpp
const std::string& a = std::string("ok");           // 延长
const std::string& b = get_string().substr(0, 3);   // 延长：substr 返回 prvalue

struct S { std::string name; };
const std::string& c = S{"x"}.name;                 // 延长：S 是被绑定子对象的「完整对象」

const std::string& d = *std::make_unique<std::string>("x");  // 不延长：绑定的是堆对象，不是临时对象

struct Holder {
  const std::string& ref;
  explicit Holder(const std::string& r) : ref(r) {}  // 不延长：构造结束，临时对象即销毁
};
Holder h(std::string("temp"));                       // h.ref 悬垂
```

判断标准：**临时对象的完整对象**会被延长（包括通过成员访问拿到的子对象）；
「用临时对象初始化引用成员」只保证到构造函数结束，「解引用临时智能指针」则完全没有延长。

```cpp
// 用析构函数的打印时机可以亲眼确认：
// case 1（绑定成员）会先打印 "still alive"，之后才打印 "~S()" —— 说明 S 被延长了。
```

### 引用成员与赋值语义

```cpp
class Holder {
 public:
  explicit Holder(int& value) : value_(value) {}
  Holder& operator=(const Holder&) = delete;   // 引用成员让赋值语义变得奇怪，通常直接禁用
 private:
  int& value_;
};
```

引用成员意味着「这个对象必须绑定到某个外部变量」，拷贝构造仍然只是复制引用（两个 Holder 指向同一个 int），
赋值则根本无法重新绑定。多数情况下这不该出现在你的设计里。

## 结构化绑定（C++17）

```cpp
std::pair<int, std::string> p{1, "one"};
auto [id, name] = p;         // 拷贝
auto& [rid, rname] = p;      // 引用，可修改 p
const auto& [cid, cname] = p;

for (const auto& [key, value] : my_map) { ... }   // 遍历 map 的标配
```

`auto [a, b] = expr;` 中 `a`、`b` 是**新变量**（绑到隐藏的副本或引用），不是原对象的别名，
除非你显式写 `auto&`。这一点在用结构化绑定修改容器元素时最容易忘。

## 陷阱

- `T x;` 对内置类型不做初始化；类类型会调用默认构造。**尽量写 `T x{};`**。
- `int x{3.9}` 是编译错误，但 `int x = 3.9` 只是 warning——后者更危险。
- 初始化列表的求值顺序在 C++17 之前是未指定的；依赖它写代码不可移植。
- 返回 `const T&` 指向函数内局部变量 = 悬垂引用，是最常见的 UB 之一。
- 用 `auto` 接收返回引用的函数时，`auto` 会拷贝一份，可能悄悄改变语义。
- 引用不能绑定到字面量（`int& r = 5;` 非法），但 `const int&` 可以（临时对象 + 延长）。

## 自测题

<details>
<summary>1. <code>std::vector&lt;int&gt; v{10};</code> 和 <code>std::vector&lt;int&gt; v(10);</code> 有什么区别？</summary>

前者是「1 个元素，值为 10」（走 `initializer_list` 构造）；后者是「10 个元素，值初始化为 0」
（走 `(size_type)` 构造）。这是列表初始化最经典的坑。
</details>

<details>
<summary>2. 为什么成员初始化列表比在构造函数体里赋值好？</summary>

成员在进入函数体前已经构造完成。体内赋值 = 默认构造 + 赋值运算符，多一次操作；
而 `const` 成员、引用成员、无默认构造的成员**只能**用初始化列表。
对 `std::string` 这种类型，差别是实打实的一次内存分配。
</details>

<details>
<summary>3. 下面代码输出什么？<br><code>int i = 1; int& r = i; int j = 2; r = j; std::cout &lt;&lt; i &lt;&lt; j;</code></summary>

输出 `22`。`r = j` 是**赋值**，把 `j` 的值写进 `r` 所指的对象（即 `i`），引用本身仍然绑定 `i`。
引用一旦初始化就不能改绑，这是它与指针最本质的区别。
</details>

<details>
<summary>4. <code>const std::string&amp; s = make_string();</code> 安全吗？</summary>

安全，前提是 `make_string()` 返回 `std::string`（按值）。临时对象被绑定到 `const&` 上，
生命周期延长到 `s` 的作用域结束。但如果返回的是 `const std::string&` 指向函数内局部变量，
那引用本身就是悬垂的，延长规则救不了。
</details>

<details>
<summary>5. 为什么不建议在头文件里用 <code>using namespace std;</code>？</summary>

头文件会被无数翻译单元包含，`using namespace std;` 会把 `std` 里成百上千个名字注入到
每个包含者的全局作用域，可能与你自己的 `count`、`distance`、`data` 等名字冲突，
而且冲突点离引入点很远，极难排查。
</details>

## 延伸

- [cppreference: Initialization](https://en.cppreference.com/w/cpp/language/initialization)
- [cppreference: Reference initialization](https://en.cppreference.com/w/cpp/language/reference_initialization)
- [C++ Core Guidelines: ES.23 优先使用 `{}`](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Res-list)
- 配套实验：[lab01 · 类型、结构体与值语义](../labs/lab01-types-and-structs)
