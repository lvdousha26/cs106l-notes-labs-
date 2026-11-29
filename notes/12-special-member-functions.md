# 12 · Special Member Functions

> 2026 Fall 第 12 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-12-SpecialMemberFunctions.pdf)
> 一句话：编译器会替你写六个函数；一旦你写了其中一个，剩下的可能就不再生成——这是 Rule of Five 的全部由来。

## 这一讲想解决什么问题

一个空类 `class Empty {};` 并不是「什么都没有」：编译器为它生成了默认构造、析构、
拷贝构造、拷贝赋值、移动构造、移动赋值。这些默认实现做「逐成员拷贝/移动」。
当类**拥有资源**（堆内存、文件句柄）时，逐成员拷贝指针会导致双重释放。
你必须知道：编译器生成了什么、什么时候不再生成、以及手写时该遵循什么规则。

## 六个特殊成员

```cpp
class Widget {
 public:
  Widget() = default;                             // 1. 默认构造
  ~Widget() = default;                            // 2. 析构
  Widget(const Widget&) = default;                // 3. 拷贝构造
  Widget& operator=(const Widget&) = default;     // 4. 拷贝赋值
  Widget(Widget&&) noexcept = default;            // 5. 移动构造
  Widget& operator=(Widget&&) noexcept = default; // 6. 移动赋值
};
```

## 生成规则（C++11 起）

| 你声明了… | 默认构造 | 析构 | 拷贝构造 | 拷贝赋值 | 移动构造 | 移动赋值 |
|-----------|----------|------|----------|----------|----------|----------|
| 什么都没写 | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| 任意构造函数 | ❌ | ✅ | ✅ | ✅ | ✅ | ✅ |
| 析构函数 | ✅ | — | ✅ | ✅ | ❌ | ❌ |
| 拷贝构造 或 拷贝赋值 | ✅ | ✅ | — | ✅ | ❌ | ❌ |
| 移动构造 | ✅ | ✅ | ❌ | ❌ | — | ❌ |
| 移动赋值 | ✅ | ✅ | ❌ | ❌ | ❌ | — |
| `= delete` 某个 | 按上表 | | | | | |

本机用一个计数成员的类把六种情况都跑了一遍（`g++ -std=c++20`），结果与上表一致：

```text
无声明          move-ctor: moves=1 | move-assign: moves=1
声明析构        move-ctor: copies=1 | move-assign: copies=1
声明拷贝构造    move-ctor: copies=1 | move-assign: copies=1
声明拷贝赋值    move-ctor: copies=1 | move-assign: copies=1
声明移动构造    move-ctor: moves=1  | move-assign: deleted
声明移动赋值    move-ctor: deleted
```

注意「声明移动构造」那一行：移动赋值不是「退化成拷贝」，而是**被删除**——
因为拷贝操作也一起没了，`c = std::move(b)` 会直接编译失败。

两条容易记错：

1. **声明析构函数会抑制移动操作**（编译器认为你要手动管理资源，不敢替你移动），
   但拷贝操作仍然生成——于是 `vector` 扩容时退化成拷贝。
2. **声明移动操作会删除拷贝操作**。想让类型既可移动又可拷贝，两个都要显式 `= default`。

```cpp
class Resource {
 public:
  ~Resource();                              // 只写了析构
  // 结果：拷贝仍可用（危险！），移动不再生成
};
```

## 深拷贝 vs 浅拷贝

```cpp
class Buffer {
 public:
  explicit Buffer(std::size_t n) : data_(new char[n]), size_(n) {}
  ~Buffer() { delete[] data_; }
 private:
  char* data_;
  std::size_t size_;
};
```

默认拷贝构造做的是 `data_ = other.data_`（浅拷贝）。两个对象指向同一块内存，
析构时 `delete[]` 两次 → 双重释放。内存管理类的正确做法是**深拷贝**：

```cpp
Buffer(const Buffer& other) : data_(new char[other.size_]), size_(other.size_) {
  std::memcpy(data_, other.data_, size_);
}
```

## Rule of Three / Five / Zero

- **Rule of Three**（C++11 前）：需要自定义析构、拷贝构造、拷贝赋值中的**任何一个**，
  通常三个都需要。
- **Rule of Five**（C++11 起）：再加上移动构造、移动赋值，共五个。
- **Rule of Zero**：优先设计成「不需要手动管理资源」——用 `std::vector`、`std::string`、
  `unique_ptr` 作为成员，让它们的析构替你工作。这时六个特殊成员全部 `= default` 即可。

```cpp
// Rule of Zero：一行资源管理代码都没有，但完全正确
class Config {
 private:
  std::string name_;
  std::vector<int> values_;
  std::unique_ptr<Impl> impl_;
};
```

**绝大多数类应该遵循 Rule of Zero。** 只有在写容器、智能指针、文件包装这类「资源管理类」时，
才需要 Rule of Five。

## 拷贝赋值：copy-and-swap

```cpp
class String {
 public:
  String& operator=(const String& other) {
    if (this == &other) return *this;     // 自赋值保护
    String copy(other);                   // 先拷贝（可能抛异常）
    swap(copy);                           // 再交换（不抛）
    return *this;
  }

  void swap(String& other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
  }

 private:
  char* data_ = nullptr;
  std::size_t size_ = 0;
};
```

优点：

1. **强异常安全**：拷贝失败时 `*this` 完全没变；
2. **自赋值安全**：拷贝完成后才动原对象；
3. 复用拷贝构造，逻辑集中在一处。

代价：多一次拷贝（对 `String` 来说可接受；对超大对象可以用「先检查再释放」的写法换性能）。

## 移动操作

```cpp
String(String&& other) noexcept
    : data_(other.data_), size_(other.size_) {
  other.data_ = nullptr;      // 源对象进入「有效但未指定」状态
  other.size_ = 0;
}

String& operator=(String&& other) noexcept {
  if (this != &other) {
    delete[] data_;           // 先释放自己的资源
    data_ = other.data_;
    size_ = other.size_;
    other.data_ = nullptr;
    other.size_ = 0;
  }
  return *this;
}
```

三个要点：

1. **`noexcept` 不是可选的**：`std::vector` 扩容时用 `move_if_noexcept`，
   移动构造不标 `noexcept` 就退化成拷贝（详见 [14 Move Semantics](14-move-semantics.md)）；
2. **源对象必须保持可析构**：把指针置空，不能让它指向已转移的内存；
3. **自移动赋值要防**：`s = std::move(s)` 虽然少见，但不防就是双重释放。

> **实测**：`std::vector` 扩容 10 万次 `emplace_back`，移动构造不标 `noexcept` 时耗时约为
> 标 `noexcept` 的 **2×**——因为 `move_if_noexcept` 选择了拷贝。
> 数据与复现脚本见 [`docs/benchmarks.md`](../docs/benchmarks.md) 的 `noexcept-move` 组。

## `= default` 与 `= delete`

```cpp
class NonCopyable {
 public:
  NonCopyable() = default;
  NonCopyable(const NonCopyable&) = delete;
  NonCopyable& operator=(const NonCopyable&) = delete;
};

class Base {
 public:
  virtual ~Base() = default;         // 多态基类必须有虚析构
};
```

`= delete` 比「声明为 private 且不定义」好：错误发生在编译期且信息明确（
「use of deleted function」），而不是链接期。

删除的常见用途：

- 禁止拷贝（文件句柄、互斥锁、线程）；
- 禁止某些隐式转换（`void f(int) = delete;` 阻止 `double` 隐式转 `int` 调用）；
- 禁止在栈上构造（`void* operator new(std::size_t) = delete;`）。

## 析构函数

```cpp
class Base {
 public:
  virtual ~Base() = default;    // 通过基类指针 delete 派生对象时必须 virtual
};

class Derived : public Base {
 public:
  ~Derived() override { /* 释放派生资源 */ }
};
```

- 多态基类的析构函数必须是 `virtual`，否则 `delete base_ptr` 只调用基类析构 → 派生资源泄漏；
- 析构函数默认 `noexcept`，**不要让它抛异常**（栈展开时抛异常直接 `std::terminate`）；
- 析构顺序：派生类 → 成员（逆声明序）→ 基类。

## 完整示例

```cpp
class Buffer {
 public:
  explicit Buffer(std::size_t n) : data_(new char[n]{}), size_(n) {}

  Buffer(const Buffer& other) : data_(new char[other.size_]), size_(other.size_) {
    std::copy(other.data_, other.data_ + size_, data_);
  }

  Buffer(Buffer&& other) noexcept : data_(other.data_), size_(other.size_) {
    other.data_ = nullptr;
    other.size_ = 0;
  }

  Buffer& operator=(const Buffer& other) {
    Buffer copy(other);
    swap(copy);
    return *this;
  }

  Buffer& operator=(Buffer&& other) noexcept {
    if (this != &other) {
      delete[] data_;
      data_ = std::exchange(other.data_, nullptr);
      size_ = std::exchange(other.size_, 0);
    }
    return *this;
  }

  ~Buffer() { delete[] data_; }

  void swap(Buffer& other) noexcept {
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
  }

 private:
  char* data_ = nullptr;
  std::size_t size_ = 0;
};
```

`std::exchange(obj, new_value)` 返回旧值并把 `obj` 设为新值，正好用于「偷走再置空」。

## 陷阱

- 只写析构不写拷贝 → 默认浅拷贝 + 双重释放（编译器不会阻止你）。
- 写了移动构造但没标 `noexcept` → `vector` 扩容退化成拷贝，性能悄悄下降。
- 移动后继续使用源对象（除了赋值/析构）→ 「有效但未指定」的值，逻辑错误。
- 拷贝赋值忘记自赋值检查 → `s = s` 时先释放再读，UB。
- 多态基类析构不是 `virtual` → 派生类资源泄漏。
- 在构造函数/析构函数里调用虚函数 → 派生部分还没构造/已经销毁，调用不到派生实现。
- `= default` 的移动操作在成员不可移动时会被**删除**（不报错，直到你调用它）。

## 自测题

<details>
<summary>1. 为什么声明了析构函数，移动构造就不再生成？</summary>

标准假设：写析构函数意味着你在手动管理资源，编译器不敢替你「偷」资源（默认的移动是逐成员移动，
对裸指针只是复制指针，会造成双重释放）。所以它只保留拷贝（同样危险），把决定权交给你。
这就是「Rule of Five」要你五个一起写的原因。
</details>

<details>
<summary>2. copy-and-swap 的强异常安全是什么意思？</summary>

如果拷贝构造抛异常，`*this` 还没有被修改，对象保持原状——操作「要么完全成功，要么完全不变」。
对比「先 delete 再 new」的写法：一旦 new 抛异常，对象就处于半销毁状态。
</details>

<details>
<summary>3. 移动构造为什么应该标 <code>noexcept</code>？</summary>

`std::vector` 扩容时要在「移动旧元素」和「拷贝旧元素」之间选。它用
`std::move_if_noexcept`：移动构造可能抛异常时，为了强异常安全，宁可拷贝。
所以不标 `noexcept` 的移动构造函数实际上不会被 `vector` 使用。
</details>

<details>
<summary>4. <code>= delete</code> 和「声明为 private 但不定义」有什么区别？</summary>

`= delete` 在编译期就报错，参与重载决议（被删除的函数仍是最佳匹配，然后报「使用已删除函数」），
错误信息清晰。private 未定义的做法要到链接期才报错，而且友元/成员函数仍可调用。
</details>

<details>
<summary>5. 什么时候应该用 Rule of Zero 而不是 Rule of Five？</summary>

当类的成员自己就能正确管理资源时（`std::string`、`std::vector`、`unique_ptr`）。
这时编译器生成的六个函数全部正确，你写任何一行都是多余的。只有当你**直接持有**裸资源
（`new` 出来的指针、`FILE*`、`int` 文件描述符）时才需要 Rule of Five。
</details>

## 延伸

- [cppreference: Special member functions](https://en.cppreference.com/w/cpp/language/member_functions#Special_member_functions)
- [cppreference: Rule of three/five/zero](https://en.cppreference.com/w/cpp/language/rule_of_three)
- 配套实验：[lab08 · 特殊成员函数与移动语义](../labs/lab08-special-member-functions)
