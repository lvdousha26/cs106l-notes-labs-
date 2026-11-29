# 11 · Operator Overloading & Static

> 2026 Fall 第 11 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-11-OperatorOverloadingAndStatic.pdf)
> 一句话：运算符重载不是「炫技」，而是让你的类型在通用代码里「看起来像内置类型」。

## 这一讲想解决什么问题

`Money a, b; a + b` 比 `a.add(b)` 更自然，`std::cout << a` 比 `a.print(std::cout)` 更符合习惯。
运算符重载让自定义类型融入语言和标准库（算法、流、容器都依赖 `==`、`<`、`<<`）。
但它也容易被滥用：重载 `+` 做减法、重载 `,` 改变求值顺序，都会让代码变得不可预测。

## 能重载什么

| 可以重载 | 不能重载 |
|----------|----------|
| `+ - * / % ^ & \| ~ ! = < > += -= *= /= %= ^= &= \|= << >> >>= <<= == != <= >= && \|\| ++ -- , ->* -> () [] new delete` | `.` `::` `?:` `sizeof` `typeid` `alignof` `.*` 预处理指令 |

两条硬约束：

1. **不能发明新运算符**，也不能改变优先级/结合性/操作数个数；
2. **至少一个操作数是用户定义类型**（不能重载 `int + int`）。

## 成员 vs 非成员

```cpp
class Money {
 public:
  Money& operator+=(const Money& other);          // 成员：修改自己，返回引用
  friend Money operator+(Money lhs, const Money& rhs);  // 非成员：对称
};
```

规则：

- **修改左操作数**的运算符（`+=`、`-=`、`++`、`=`）做成成员；
- **对称**的运算符（`+`、`-`、`==`、`<`）做成非成员（通常是 `friend`），
  这样 `a + b` 和 `b + a` 都能工作，隐式转换对两边一视同仁；
- `<<` / `>>` 必须是非成员（左操作数是流）；
- `()`、`[]`、`->`、`=` 必须是成员。

```cpp
class Money {
 public:
  explicit Money(long long cents);
  friend Money operator*(Money lhs, int factor) { return lhs *= factor; }
  friend Money operator*(int factor, Money rhs) { return rhs *= factor; }
};
```

只写成员版本 `Money operator*(int)` 时，`2 * price` 编译不过，因为左操作数 `2` 不是 `Money`。

## 返回值约定

| 运算符 | 返回 | 原因 |
|--------|------|------|
| `+=` `-=` `*=` | `T&` | 支持链式调用，与内置类型一致 |
| `+` `-` `*` | `T`（按值） | 产生新对象 |
| `++it` | `T&` | 前置：返回自增后的自身 |
| `it++` | `T`（旧值副本） | 后置：返回自增前的值 |
| `==` `<` | `bool`（或 `<=>`） | 比较结果 |
| `<<` `>>` | `stream&` | 支持链式 |
| `[]` | `T&` / `const T&` | 可读可写 / 只读 |

### 用复合赋值实现算术

```cpp
Money& operator+=(const Money& other) {
  cents_ += other.cents_;
  return *this;
}

friend Money operator+(Money lhs, const Money& rhs) {
  return lhs += rhs;      // 左操作数按值传入：既支持拷贝，也能接收右值
}
```

一个实现，两处复用；按值接收左操作数还顺便获得了「右值可以直接移动」的优化。

### 前置与后置 `++`

```cpp
Counter& operator++() {          // 前置
  ++value_;
  return *this;
}

Counter operator++(int) {        // 后置：int 是哑参数，用来区分重载
  Counter old = *this;
  ++value_;
  return old;
}
```

后置必须返回副本（要保留旧值），所以有额外开销。循环里优先用 `++it`。

## C++20：`<=>` 一次生成六个比较

```cpp
class Version {
 public:
  auto operator<=>(const Version&) const = default;   // 自动生成 < <= > >=
  bool operator==(const Version&) const = default;    // == 和 !=
 private:
  int major_, minor_, patch_;
};
```

`<=>` 返回 `std::strong_ordering` / `weak_ordering` / `partial_ordering`。
默认实现按成员顺序做字典序比较，等价于「手写六个运算符且不出错」。

注意：`<=>` 不自动生成 `==`，需要单独 `= default`（两者都写才完整）。

## 流运算符

```cpp
friend std::ostream& operator<<(std::ostream& os, const Money& money) {
  return os << money.to_string();
}

friend std::istream& operator>>(std::istream& is, Money& money) {
  long long cents = 0;
  if (is >> cents) money = Money(cents);
  return is;                       // 失败时让流自己带状态
}
```

要点：返回引用、不要 `endl`、失败时不要修改目标对象。

## `operator()`：函数对象

```cpp
struct Hash {
  std::size_t operator()(const std::string& s) const {
    std::size_t h = 1469598103934665603ull;
    for (char c : s) { h ^= static_cast<unsigned char>(c); h *= 1099511628211ull; }
    return h;
  }
};
```

这就是 lambda 的底层形态。函数对象可以带状态、可以作为模板参数（零开销）。

## `operator[]`

```cpp
class Buffer {
 public:
  char& operator[](std::size_t i) { return data_[i]; }
  const char& operator[](std::size_t i) const { return data_[i]; }
};
```

- 两个版本：非 const 返回可写引用，const 返回只读引用；
- `operator[]` 通常**不做边界检查**（和内置数组一致），需要检查就另提供 `at()`；
- 多维下标（`m[i][j]`）一般通过返回代理对象实现，或者用 `operator()(i, j)` 更简单。

## 类型转换运算符

```cpp
class Handle {
 public:
  explicit operator bool() const { return ptr_ != nullptr; }   // 推荐：explicit
  operator int() const = delete;                                // 禁止意外转 int
 private:
  void* ptr_ = nullptr;
};
```

`explicit operator bool()` 是「可检查性」的标准做法：`if (h)` 可用，`int x = h;` 被阻止。
不加 `explicit` 的转换运算符会参与隐式转换链，制造难以发现的 bug。

## 不要重载的运算符

```cpp
bool operator&&(const A&, const A&);   // 失去短路求值！
bool operator||(const A&, const A&);
void operator,(const A&, const A&);    // 失去序列点语义
```

内置的 `&&` / `||` 有短路语义，重载后变成普通函数调用，两边都会被求值。
逗号运算符重载后不再保证从左到右的求值顺序。**这三个不要碰。**

`operator&` 也不建议重载（除非你在写智能指针之类的库），否则取地址的语义会变得诡异。

## `static` 成员

```cpp
class Account {
 public:
  static int live_accounts() noexcept { return live_count_; }
  static constexpr int kMaxNameLength = 32;      // 编译期常量，不占对象空间
 private:
  inline static int live_count_ = 0;             // C++17：唯一实例，类内定义
};
```

| | 普通成员 | 静态成员 |
|---|----------|----------|
| 存储 | 每个对象一份 | 全程序一份 |
| 访问 | `obj.x` / `this->x` | `Class::x` |
| 函数里有 `this` | 有 | 无 |
| 生命周期 | 跟随对象 | 程序启动到结束（或首次使用） |

### 局部静态：函数内的「懒初始化单例」

```cpp
Logger& logger() {
  static Logger instance;     // C++11 起线程安全的懒初始化
  return instance;
}
```

局部静态在**第一次执行到声明时**构造，程序结束时按构造逆序析构。C++11 保证初始化线程安全，
这是最简洁的单例写法（比双检锁正确得多）。

### 静态成员的初始化顺序问题

不同翻译单元的全局/静态对象初始化顺序未定义。跨文件依赖时可能用到「还没构造的对象」。
局部静态 + 函数访问（如上）可以规避：用到时才构造，顺序确定。

## 陷阱

- `operator+` 返回引用 → 悬垂（返回的是局部变量）。
- 比较运算符没有保持一致性：`a == b` 为 true 但 `a < b` 也为 true。
- 重载 `&&`/`||`/`,` → 语义变化，几乎总是错的。
- 隐式转换运算符太多 → 重载决议出现意外候选，报错莫名其妙。
- `operator[]` 的 const 版本返回非 const 引用 → const 承诺被绕过。
- 静态成员变量在头文件里定义（非 `inline`）→ 每个翻译单元一份 → 重复定义。
- 在静态初始化阶段使用 `std::cout` 等全局对象 → 可能还没构造。

## 自测题

<details>
<summary>1. <code>operator+</code> 应该返回 <code>T</code> 还是 <code>T&amp;</code>？</summary>

返回 `T`（按值）。加法产生一个新对象，返回引用只能指向局部变量（悬垂）或某个操作数
（语义错误）。编译器会对返回值做 RVO/移动，不会有额外拷贝。
</details>

<details>
<summary>2. 为什么 <code>operator&lt;&lt;</code> 不能是成员函数？</summary>

成员函数的左操作数是对象本身，`a << cout` 的写法与习惯相反。要做成
`cout << a`，左操作数必须是 `ostream`，所以只能是非成员函数（通常是 `friend`）。
</details>

<details>
<summary>3. <code>2 * money</code> 编译不过，怎么改？</summary>

补一个「int 在前」的非成员版本：
`friend Money operator*(int factor, Money rhs) { return rhs *= factor; }`。
只写成员版本时，编译器要求左操作数是 `Money`，`2` 无法隐式转换为 `Money`（构造函数是 explicit）。
</details>

<details>
<summary>4. <code>explicit operator bool()</code> 相比 <code>operator bool()</code> 好在哪？</summary>

阻止隐式转换链：没有 `explicit` 时，`int x = handle;`、`handle + 1` 都可能意外成立，
还会让重载决议多出莫名其妙的候选。`explicit` 只允许「按布尔语境使用」（`if`、`!`、`&&`）。
</details>

<details>
<summary>5. 局部静态对象什么时候构造、什么时候析构？线程安全吗？</summary>

第一次执行到声明语句时构造（懒初始化），程序结束时按构造的逆序析构。
C++11 起标准保证初始化过程线程安全（多个线程同时首次调用只会构造一次）。
析构阶段的线程安全需要自己保证（通常程序已退出，问题不大）。
</details>

## 延伸

- [cppreference: Operator overloading](https://en.cppreference.com/w/cpp/language/operators)
- [cppreference: Three-way comparison](https://en.cppreference.com/w/cpp/language/operator_comparison#Three-way_comparison)
- 配套实验：[lab05 · 类、封装与运算符重载](../labs/lab05-classes)
