# 14 · Move Semantics

> 2026 Fall 第 14 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-13-MoveSemantics.pdf)
> 一句话：`std::move` 不移动任何东西，它只是把左值标记成「可以被偷」。

## 这一讲想解决什么问题

C++11 之前，把 `std::vector` 从一个函数返回、或者放进容器，都要深拷贝一遍——即便源对象
马上就要销毁。移动语义回答的是：**能不能把即将消失的对象的资源「偷」过来，而不是复制？**
要做到这点，语言需要三样东西：值类别（区分「即将消失」）、右值引用（能绑定到它）、
以及一套让编译器自动选择移动的规则。

## 值类别

| 类别 | 含义 | 例子 |
|------|------|------|
| lvalue | 有名字、有稳定地址 | 变量 `x`、`*p`、`a[i]`、返回 `T&` 的函数 |
| xvalue | 即将被销毁的「将亡值」 | `std::move(x)`、返回 `T&&` 的函数 |
| prvalue | 纯右值，没有对象身份 | `42`、`a + b`、返回 `T` 的函数 |

- lvalue + xvalue 统称 **glvalue**（有身份）；
- xvalue + prvalue 统称 **rvalue**（可移动）。

```cpp
int x = 1;
int&& r = std::move(x);    // r 是右值引用，但 r 本身是 lvalue！
int&& s = 2;               // 绑定到 prvalue，生命周期延长
```

**关键**：`r` 有名字，所以它是左值。把 `r` 传给下一个函数时，如果不 `std::move`，
它会以左值身份传递，触发拷贝。

## `std::move` 到底是什么

```cpp
template <typename T>
constexpr std::remove_reference_t<T>&& move(T&& t) noexcept {
  return static_cast<std::remove_reference_t<T>&&>(t);
}
```

它就是一个 `static_cast` 到右值引用。**没有移动任何字节**。真正的移动发生在
「用这个右值调用移动构造/移动赋值」的时候。

```cpp
std::string a = "hello";
std::string b = std::move(a);   // 这里才发生移动：b 偷走 a 的缓冲区
// a 现在处于「有效但未指定」状态，通常为空
```

## 移动构造与移动赋值

```cpp
class Buffer {
 public:
  Buffer(Buffer&& other) noexcept
      : data_(other.data_), size_(other.size_) {
    other.data_ = nullptr;
    other.size_ = 0;
  }

  Buffer& operator=(Buffer&& other) noexcept {
    if (this != &other) {
      delete[] data_;
      data_ = std::exchange(other.data_, nullptr);
      size_ = std::exchange(other.size_, 0);
    }
    return *this;
  }
};
```

移动的本质是**转移资源所有权**：把指针/句柄复制过来，把源对象置为安全的空状态。
复杂度 O(1)，而深拷贝是 O(n)。

![移动语义：转移指针而不是复制字节](../docs/diagrams/move-semantics.svg)

### 移后状态

标准只保证「有效但未指定」（valid but unspecified）：对象可以析构、可以赋值、
可以调用不依赖具体值的前置条件。**不要**假设它一定为空，也不要继续读它的值。

```cpp
std::string s = "hello";
std::string t = std::move(s);
s.clear();              // 合法：重新赋予确定状态
s = "world";            // 合法
std::cout << s.size();  // 合法，但读 s 的内容属于「未指定」
```

## `noexcept` 与 `move_if_noexcept`

```cpp
std::vector<Buffer> v;
v.reserve(1);
v.push_back(Buffer(10));
v.push_back(Buffer(10));   // 扩容：如果移动构造不是 noexcept，这里会拷贝！
```

`vector` 扩容要保证强异常安全：如果移动过程中抛异常，旧元素已经被改坏，无法回滚。
于是它用 `std::move_if_noexcept`：移动构造是 `noexcept` 才移动，否则拷贝。

```cpp
static_assert(std::is_nothrow_move_constructible_v<Buffer>);
```

这是「标了 `noexcept` 才有性能」的最真实例子。**所有移动操作都应该 `noexcept`**
（移动一个指针/句柄本来就不会失败）。

## 拷贝省略（RVO / NRVO）

```cpp
std::vector<int> make() {
  std::vector<int> v(1000);
  return v;              // NRVO：直接在调用方的位置构造，零拷贝零移动
}

auto x = make();
```

C++17 起，返回 prvalue（`return std::vector<int>(1000);`）**强制**省略拷贝，
对象直接在目标位置构造。NRVO（具名返回值优化）是允许但不强制的优化，
主流编译器都会做。

因此：

```cpp
return std::move(local);   // 反模式！阻止 NRVO，强制一次移动
return local;              // 正确：编译器会选择 NRVO 或移动
```

## 通用引用与完美转发

```cpp
template <typename T>
void wrapper(T&& arg) {          // 转发引用，不是右值引用
  target(std::forward<T>(arg));  // 保持左值/右值属性
}

std::string s = "x";
wrapper(s);                    // T = std::string&，target 收到左值
wrapper(std::string("x"));     // T = std::string，target 收到右值
```

`std::forward<T>` 在 `T` 是左值引用时返回左值，否则返回右值。它是「把参数原样传给下一层」
的唯一正确方式。`std::move` 则无条件转成右值——用在转发场景会误伤左值。

## 移动不总是更快

```cpp
std::string small = "hi";          // 短字符串优化（SSO），数据在栈上
std::string copy = std::move(small);   // 仍然要逐字节复制那 2 个字符
```

- 小对象（`int`、`std::array<int,4>`）移动和拷贝一样；
- `std::string` 的 SSO 让短字符串根本没有堆缓冲区，移动退化为拷贝；
- `std::array<T,N>` 的移动是逐元素移动，O(N)。

移动的收益来自「转移资源所有权」，没有资源可转移时就没有收益。

## 什么时候需要自己写移动

| 情况 | 做法 |
|------|------|
| 成员都是 RAII 类型（`string`/`vector`/`unique_ptr`） | Rule of Zero，全部 `= default` |
| 直接持有裸资源（`new`、`FILE*`、fd） | Rule of Five，手写移动并置空源对象 |
| 类型本身是「句柄」（`unique_ptr` 的包装） | 手写移动，删除拷贝 |
| 多态基类 | 虚析构 + 移动/拷贝按需，注意切片 |

## 陷阱

- `std::move` 之后继续使用源对象的值 → 未指定行为。
- `const` 对象无法移动：`const std::string s; auto t = std::move(s);` 调用的是拷贝构造
  （`const T&&` 绑定不到 `T&&`）。
- 返回 `std::move(local)` → 阻止 NRVO。
- 移动构造没标 `noexcept` → 容器扩容退化成拷贝。
- 移动赋值忘记释放自己的旧资源 → 泄漏。
- 移动赋值不检查自赋值 → `s = std::move(s)` 时先释放再读，UB。
- 对 `std::vector` 的元素 `std::move` 后继续遍历 → 元素处于未指定状态。

## 自测题

<details>
<summary>1. <code>std::move(x)</code> 会修改 <code>x</code> 吗？</summary>

不会。它只返回一个 `T&&` 类型的引用，是纯粹的编译期类型转换，没有任何运行期动作。
`x` 被修改是因为随后调用了移动构造/移动赋值，那个函数内部把 `x` 的资源偷走了。
</details>

<details>
<summary>2. 为什么 <code>int&& r = std::move(x); f(r);</code> 里 <code>f</code> 收到的是左值？</summary>

`r` 是一个有名字的变量，有名字就是左值——即使它的类型是右值引用。要把它当右值传出去，
必须写 `f(std::move(r))`。这是初学者最容易困惑的一点：**类型是右值引用 ≠ 表达式是右值**。
</details>

<details>
<summary>3. <code>return std::move(v);</code> 为什么是反模式？</summary>

它把返回值变成一个右值表达式，阻止了 NRVO（具名返回值优化）。编译器本来可以直接在
调用方位置构造 `v`，零开销；加上 `std::move` 后至少多一次移动构造。
正确写法是 `return v;`，编译器会在 NRVO 不可用时自动移动。
</details>

<details>
<summary>4. 移动构造为什么通常标 <code>noexcept</code>，而拷贝构造不标？</summary>

移动只是转移指针/句柄，不分配内存，不会失败；拷贝要分配内存，可能抛 `bad_alloc`。
`noexcept` 让 `vector` 在扩容时敢用移动（否则为了强异常安全只能拷贝）。
</details>

<details>
<summary>5. 一个类声明了移动构造，还能拷贝吗？</summary>

不能，拷贝构造和拷贝赋值会被**隐式删除**（因为编译器认为「你能移动，说明资源不可共享」）。
需要两者都有就显式写 `Widget(const Widget&) = default;`。反过来，声明拷贝操作会抑制移动操作。
</details>

## 延伸

- [cppreference: Value categories](https://en.cppreference.com/w/cpp/language/value_category)
- [cppreference: std::move](https://en.cppreference.com/w/cpp/utility/move)
- [cppreference: Copy elision](https://en.cppreference.com/w/cpp/language/copy_elision)
- 配套实验：[lab08 · 特殊成员函数与移动语义](../labs/lab08-special-member-functions)
