# 07 · Classes

> 2026 Fall 第 7 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-07-Classes.pdf)
> 一句话：类的价值不在「把函数和数据放在一起」，而在「用一个接口维持一条不变式」。

## 这一讲想解决什么问题

写 `struct` 时，任何人都能改任何字段；一旦字段之间有约束（余额不能为负、大小与缓冲区必须匹配），
你就要在每个使用点重复检查，迟早漏掉一处。类的作用是把这条约束**收口**到少数几个成员函数里，
让对象在任何时刻都处于合法状态。

## 类的基本结构

```cpp
class Account {
 public:                       // 对外接口
  explicit Account(std::string owner, Money opening = Money{});

  const std::string& owner() const noexcept;
  Money balance() const noexcept;

  void deposit(Money amount);   // 修改状态，维持不变式
  void withdraw(Money amount);

 private:                      // 实现细节
  std::string owner_;
  Money balance_;
  std::vector<Money> history_;
};
```

三个访问级别：

| 级别 | 谁能访问 |
|------|----------|
| `public` | 任何人 |
| `protected` | 本类及派生类 |
| `private` | 仅本类（及友元） |

`class` 默认 `private`，`struct` 默认 `public`——这是两者唯一的语言差别。

## 构造函数

```cpp
class Widget {
 public:
  Widget() = default;                              // 默认构造
  Widget(int id) : id_(id) {}                      // 带参
  Widget(int id, std::string name)
      : Widget(id) { name_ = std::move(name); }    // 委托构造（C++11）
  explicit Widget(const char* text);               // 阻止隐式转换

 private:
  int id_ = 0;
  std::string name_;
};
```

### `explicit` 挡什么

```cpp
void draw(const Widget& w);

draw(42);          // 若 Widget(int) 不是 explicit：隐式构造一个 Widget(42)，可能不是你想要的
draw(Widget(42));  // 明确
```

单参数构造函数默认应该加 `explicit`，除非「从 T 到本类型」的转换是**语义上自然**的
（比如 `std::string` 从 `const char*` 构造）。`explicit` 也适用于转换运算符：
`explicit operator bool()` 让 `if (obj)` 可用，但阻止 `int x = obj;`。

### 成员初始化顺序

成员按**声明顺序**初始化，与初始化列表的书写顺序无关：

```cpp
class Bad {
 public:
  Bad(int n) : b_(n), a_(b_ + 1) {}   // 先初始化 a_，此时 b_ 还是不确定值
 private:
  int a_;
  int b_;
};
```

编译器的 `-Wreorder` 会警告，但不会拒绝编译。写初始化列表时保持与声明同序，
并且让后面的成员不依赖前面的成员。

### 默认构造被什么时候抑制

一旦你声明了任何构造函数，编译器就不再生成默认构造函数：

```cpp
class NoDefault {
 public:
  NoDefault(int x) : x_(x) {}
 private:
  int x_;
};

NoDefault a;        // 错误：没有默认构造函数
NoDefault b(1);     // 正确
```

需要两者都有就写 `NoDefault() = default;`。

## `const` 成员函数

```cpp
class Buffer {
 public:
  std::size_t size() const noexcept { return data_.size(); }   // 不修改对象
  char& at(std::size_t i) { return data_.at(i); }
  const char& at(std::size_t i) const { return data_.at(i); }  // 重载：const 对象只读

 private:
  std::vector<char> data_;
};
```

- `const` 成员函数里 `this` 的类型是 `const Buffer*`，所有成员都是只读的；
- **只写非 const 版本**，`const Buffer&` 就调不了；**只写 const 版本**，非 const 对象也改不了；
- 成员函数是否 `const` 是接口的一部分，不是实现细节。编译器用它做重载决议。

`mutable` 允许在 `const` 成员函数里修改某个成员（用于缓存、计数器、互斥锁）：

```cpp
class Cache {
 public:
  int get(int key) const {
    if (!loaded_) { data_ = load(); loaded_ = true; }   // 只读接口，内部缓存
    return data_;
  }
 private:
  mutable bool loaded_ = false;
  mutable int data_ = 0;
};
```

## `this`

```cpp
class Counter {
 public:
  Counter& increment() {
    ++value_;
    return *this;         // 返回自身，支持链式调用
  }
  bool same(const Counter& other) const { return this == &other; }
 private:
  int value_ = 0;
};
```

`this` 是指向当前对象的指针；在 `const` 成员函数里是 `const Counter*`。
静态成员函数没有 `this`。

## `static` 成员

```cpp
class Account {
 public:
  static int live_accounts() noexcept { return live_count_; }   // 静态成员函数：没有 this
 private:
  inline static int live_count_ = 0;    // C++17：类内定义，全程序唯一
};
```

| | 普通成员 | 静态成员 |
|---|----------|----------|
| 属于 | 每个对象一份 | 整个类一份 |
| 访问方式 | `obj.member` | `Class::member` |
| 有无 `this` | 有 | 无（静态函数不能访问非静态成员） |

C++17 之前静态成员变量要在 `.cpp` 里再定义一次（`int Account::live_count_ = 0;`），
否则链接错误；`inline static` 解决了这个样板。

## 友元

```cpp
class Matrix {
  friend std::ostream& operator<<(std::ostream&, const Matrix&);   // 允许访问私有成员
  friend class MatrixTest;                                          // 测试类可以看内部
};
```

友元**不是**「破坏封装」的洪水猛兽，它是「显式声明谁可以看我的内部」。
但它扩大了接口的耦合面：被友元的类一改，你的私有实现就不再自由。原则是能不用就不用，
需要运算符重载时优先用公有接口实现，实在需要访问内部再加友元。

## 类内定义 vs 类外定义

```cpp
// widget.hpp
class Widget {
 public:
  int id() const { return id_; }   // 类内定义，隐式 inline
  void draw() const;               // 声明
 private:
  int id_ = 0;
};

// widget.cpp
void Widget::draw() const { /* ... */ }
```

类内定义的成员函数默认 `inline`，可以放在头文件里被多个翻译单元包含。
类外定义放 `.cpp`，好处是修改实现不需要重新编译所有包含者（编译防火墙）。

## 前向声明与编译依赖

```cpp
// 只需要指针/引用时，不需要完整定义
class Engine;          // 前向声明

class Car {
 public:
  explicit Car(Engine* engine) : engine_(engine) {}
 private:
  Engine* engine_;     // 可以是指针/引用
};
```

如果成员是**值**（`Engine engine_;`），编译 `Car` 的翻译单元必须看到 `Engine` 的完整定义，
`#include "engine.hpp"` 不可避免。这是大型项目编译时间的头号来源，pimpl 惯用法
（`std::unique_ptr<Impl>`）就是为此而生。

## 设计建议

1. **先写不变式**（一句话：什么情况下对象是合法的），再决定哪些操作能维持它；
2. 成员函数尽量 `const`；能返回 `const&` 就不要返回副本，但**不要返回内部成员的非常量引用**
   （等于把私有状态交出去）；
3. 构造函数的职责是「建立一个合法对象」，不要在构造函数里做可能失败的业务逻辑
   （失败就抛异常，对象根本没被构造出来）；
4. 接口最小化：能不公开的就不公开，`private` 的成员永远是你可以自由修改的。

```cpp
class Hand {
 public:
  void add(Card card) { cards_.push_back(card); }
  int best_total() const;              // 派生状态，每次计算，不缓存
  const std::vector<Card>& cards() const { return cards_; }   // 只读视图
 private:
  std::vector<Card> cards_;
};
```

## 陷阱

- 返回内部成员的引用：`std::vector<int>& data()` 让调用方绕过不变式。
- 在构造函数里调用虚函数：派生类还没构造完，调用不到派生实现（详见继承那一讲）。
- `const` 成员函数里返回非 const 引用，等于开了后门（`const` 承诺失效）。
- 忘记 `noexcept`：移动构造、`swap` 不标 `noexcept`，容器扩容会退化成拷贝。
- 把析构函数写成可能抛异常：栈展开时抛异常直接 `std::terminate`。
- 静态成员变量在头文件里定义（非 `inline`）→ 每个翻译单元一份 → 重复定义错误。

## 自测题

<details>
<summary>1. 为什么单参数构造函数通常要加 <code>explicit</code>？</summary>

避免隐式转换带来的意外：`void f(const Widget&); f(42);` 会悄悄构造一个 `Widget(42)`。
隐式转换让代码「看起来能编译」，但语义未必是作者想要的。只有在转换本身自然时才放开
（如 `std::string` 接受 `const char*`）。
</details>

<details>
<summary>2. 成员初始化列表的顺序由什么决定？</summary>

由**成员在类中的声明顺序**决定，与列表书写顺序无关。所以列表顺序最好与声明顺序一致，
并且后面的成员不要依赖前面成员的初始化结果。
</details>

<details>
<summary>3. <code>const</code> 成员函数里为什么不能修改成员？</summary>

因为 `this` 的类型是 `const Class*`，通过它访问的成员都是 const 的。这既是编译期检查，
也是给调用方的承诺：可以在 `const` 对象、`const` 引用上安全调用，不必担心状态变化。
需要缓存时用 `mutable` 显式标注例外。
</details>

<details>
<summary>4. 静态成员函数能访问 <code>balance_</code> 吗？</summary>

不能。静态成员函数没有 `this`，无法知道要访问哪个对象的 `balance_`。它只能访问静态成员，
或者通过参数显式接收一个对象。
</details>

<details>
<summary>5. 为什么返回内部 <code>vector</code> 的 <code>const&amp;</code> 是安全的，返回 <code>&amp;</code> 不安全？</summary>

返回 `const&` 时调用方只能读，无法破坏「向量内容与类不变式一致」这个前提；
返回 `&` 时调用方可以 `push_back`、`clear`，类的派生状态（如缓存的总数）立刻失真。
如果确实需要外部修改，应该提供语义明确的成员函数（`add`、`remove`）。
</details>

## 延伸

- [cppreference: Classes](https://en.cppreference.com/w/cpp/language/classes)
- [C++ Core Guidelines: Classes and class hierarchies](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-class)
- 配套实验：[lab05 · 类、封装与运算符重载](../labs/lab05-classes)
