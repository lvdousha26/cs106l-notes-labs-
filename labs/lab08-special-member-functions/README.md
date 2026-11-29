# Lab 08 · 特殊成员函数与移动语义

> 对应讲次：[12 Special Member Functions](../../notes/12-special-member-functions.md)、[14 Move Semantics](../../notes/14-move-semantics.md)
> 课内对应：Day 11「Build a toy factory」、Day 12「Stop copying a million pixels」

## 目标

手写一个管理堆内存的 `String`，把 Rule of Five 完整走一遍：

1. 深拷贝：拷贝构造 / 拷贝赋值后两个对象互不影响；
2. 移动：转移缓冲区所有权，源对象进入「有效但为空」的状态；
3. copy-and-swap：自赋值安全 + 强异常安全；
4. `noexcept`：让 `std::vector` 扩容时**敢用移动**而不是退化成拷贝；
5. 用计数器把「拷贝了几次、移动了几次」变成可观测的事实。

> **实测**：移动构造标 `noexcept` 时，`vector` 扩容 10 万元素约 160 ns/元素；
> 不标时约 340 ns/元素——`move_if_noexcept` 退化成拷贝。见
> [`docs/benchmarks.md`](../../docs/benchmarks.md) 的 `noexcept-move` 组。

## 规格

接口见 [`include/string.hpp`](include/string.hpp)。

| 成员 | 要求 |
|------|------|
| `String(const char*)` | 深拷贝，`nullptr` 视为空串 |
| `String(size_t count, char ch)` | 构造 `count` 个 `ch`，`explicit` |
| `String(const String&)` | 深拷贝，`copy_count()++` |
| `String(String&&) noexcept` | 偷走缓冲区，源对象变为空，`move_count()++` |
| `operator=(const String&)` | copy-and-swap（自赋值安全） |
| `operator=(String&&) noexcept` | 释放自己的缓冲区，偷走对方的，自移动安全 |
| `~String()` | `delete[]` |
| `operator+=` / `operator+` | 支持 `s += s`（别名安全） |
| `operator==` / `<` / `<<` | 按内容比较、按字典序、按内容输出 |
| `live_instances()` / `copy_count()` / `move_count()` / `reset_stats()` | 静态观测接口 |

## 实现提示

### 1. 计数器的位置

```cpp
class String {
  inline static long long live_ = 0;
  inline static long long copies_ = 0;
  inline static long long moves_ = 0;
};
```

- 构造函数 `++live_`，析构 `--live_`；移动构造也 `++live_`（新对象诞生，源对象仍然活着）；
- `copies_` 只在**拷贝构造**里加：拷贝赋值走 copy-and-swap，内部调用了拷贝构造，所以也计一次；
- `moves_` 只在移动构造/移动赋值里加。

### 2. 移动后的源对象

```cpp
String::String(String&& other) noexcept : data_(other.data_), size_(other.size_) {
  other.data_ = nullptr;   // 关键：源对象不能继续指向同一块内存
  other.size_ = 0;
}
```

忘记置空 → 两个对象析构时 `delete[]` 同一块内存 → double free。

### 3. copy-and-swap

```cpp
String& String::operator=(const String& other) {
  String copy(other);   // 可能抛异常：此时 *this 还没变
  swap(copy);           // noexcept
  return *this;
}
```

### 4. 自赋值与自移动

- `s = s`：copy-and-swap 天然安全（先拷贝出副本）；
- `s = std::move(s)`：移动赋值里必须写 `if (this != &other)`，否则先 `delete[] data_`
  再把 `data_` 赋成同一个（已释放的）指针。

### 5. `operator+=` 的别名安全

```cpp
String& String::operator+=(const String& other) {
  const std::size_t new_size = size_ + other.size_;
  char* buffer = new char[new_size + 1];
  if (size_ > 0) std::memcpy(buffer, data_, size_);
  std::memcpy(buffer + size_, other.data_, other.size_ + 1);  // other 可能等于 *this
  delete[] data_;      // 两份都拷完之后才释放
  data_ = buffer;
  size_ = new_size;
  return *this;
}
```

## 构建与运行

```bash
cmake -S . -B build && cmake --build build -j
./build/labs/lab08-special-member-functions/lab08_demo
ctest --test-dir build -R lab08 --output-on-failure
```

预期 demo 输出（节选）：

```text
greeting      : hello (5)
copy          : Hello (original still hello)
moved         : Hello
moved-from    : "" (size 0)
concat        : hello, world
compare       : abc < abd

vector holds  : one two three
moves         : 3, copies: 0
live strings  : 3
```

`moves: 3` 说明三次 `emplace_back` 触发了两次扩容：第一次搬移 1 个元素，第二次搬移 2 个，
合计 3 次，而且**全是移动**。如果把 `noexcept` 去掉，`moves` 会变成 0、`copies` 会变成 3
（`move_if_noexcept` 选择了拷贝）。

## 验收标准

- `ctest -R lab08` 全绿；
- `static_assert(std::is_nothrow_move_constructible_v<String>)` 通过；
- 拷贝后修改副本，原对象内容不变；
- `s += s` 的结果是 `"ab" -> "abab"`；
- `std::vector<String>` 扩容时 `copy_count() == 0`；
- 作用域结束后 `live_instances()` 回到初值（配合 ASan 可验证无泄漏）。

## 思考题

<details>
<summary>1. 为什么移动构造要 <code>++live_</code>？源对象不是「没了」吗？</summary>

没有。移动构造创建了一个**新对象**，源对象依然存在（只是内部指针被置空），它仍会正常析构。
所以存活对象数 +1。直到源对象离开作用域，才 `--live_`。计数器的守恒关系是：
每次构造 +1，每次析构 -1，与「是否移动」无关。
</details>

<details>
<summary>2. 拷贝赋值走 copy-and-swap，会不会重复计数？</summary>

会，但这是有意为之：`copies_` 统计的是「拷贝构造被调用的次数」，copy-and-swap 内部确实调用了
一次拷贝构造。如果想让计数对应「用户层面的赋值次数」，需要在赋值运算符里单独计数——两种口径
都可以，关键是在 README 里说清楚。
</details>

<details>
<summary>3. 为什么 <code>operator+</code> 的参数是 <code>String lhs</code>（按值）而不是 <code>const String&</code>？</summary>

按值接收让调用方可以选择「拷贝」或「移动」进来：`a + b` 会拷贝 `a`，`std::move(a) + b`
会移动 `a`（省一次分配）。然后直接 `lhs += rhs` 复用逻辑并返回 `lhs`（NRVO/移动）。
按 `const&` 则必须先在函数内拷贝一份，失去右值优化的机会。
</details>

<details>
<summary>4. 如果忘了写移动赋值里的自赋值检查，会发生什么？</summary>

`s = std::move(s)` 时：`delete[] data_` 释放了缓冲区，接着 `data_ = other.data_` 把
（已释放的）指针赋回自己，`size_` 也变成 0。程序不会立刻崩溃，但之后任何访问都是
use-after-free，ASan 会报 heap-use-after-free。
</details>

<details>
<summary>5. 这个类可以直接换成 <code>std::string</code> 吗？</summary>

功能上可以，而且 `std::string` 有 SSO（短字符串优化）、更强的异常保证和更多接口。
这个实验的价值不在「造一个更好的 string」，而在于亲手实现一遍：资源获取即初始化、
深浅拷贝、移动的所有权转移、以及 `noexcept` 如何影响容器行为。这些是理解
`unique_ptr`/`vector` 内部实现的基础。
</details>
