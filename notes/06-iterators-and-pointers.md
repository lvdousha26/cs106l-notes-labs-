# 06 · Iterators & Pointers

> 2026 Fall 第 6 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-06-Iterators.pdf)
> 一句话：迭代器是「指针的泛化」，STL 算法只认迭代器，不认容器。

## 这一讲想解决什么问题

如果 `std::sort` 只能排 `vector`，`std::find` 只能查 `list`，STL 就得为每个容器写一遍算法。
C++ 的解法是把「遍历」抽象成一个协议：只要能 `*it` 取值、`++it` 前进、`it != end` 判断结束，
算法就能工作。这个协议就是迭代器。

## 半开区间

```cpp
std::vector<int> v{1, 2, 3, 4};
// [begin, end) 表示全部元素
for (auto it = v.begin(); it != v.end(); ++it) std::cout << *it;
```

为什么是 `[begin, end)` 而不是 `[begin, end]`：

- 空区间自然表示成 `begin == end`，不需要特例；
- 循环条件统一为 `it != end`；
- `end - begin` 就是元素个数；
- 把区间对半分不会出现「中间元素算谁的」。

`end()` 指向**最后一个元素的下一个位置**，解引用它是 UB。

## 迭代器从哪来

```cpp
v.begin();  v.end();          // 读写
v.cbegin(); v.cend();         // 只读（const_iterator）
v.rbegin(); v.rend();         // 反向
std::begin(v); std::end(v);   // 自由函数，也支持 C 数组
```

```cpp
int raw[]{1, 2, 3};
std::begin(raw);              // int*
std::size(raw);               // 3
```

`const_iterator` 与 `const iterator` 不同：

```cpp
const std::vector<int>::iterator it = v.begin();   // it 本身不能变，但 *it 可写
std::vector<int>::const_iterator cit = v.cbegin();// *cit 只读，cit 可以 ++
```

## 五个类别

| 类别 | 支持 | 典型来源 | 可用的算法 |
|------|------|----------|------------|
| input | `*`、`++`、单遍 | `istream_iterator` | `find`、`accumulate`（单遍） |
| forward | 多遍、可保存 | `forward_list` | 大部分只读算法 |
| bidirectional | `--` | `list`、`map`、`set` | `reverse`、`prev` |
| random access | `+ n`、`-`、`[]`、`<` | `vector`、`deque`、指针 | `sort`、`lower_bound` |
| contiguous (C++20) | 内存连续 | `vector`、`array`、`string` | `std::span` 构造 |

```cpp
static_assert(std::is_same_v<
    std::iterator_traits<std::vector<int>::iterator>::iterator_category,
    std::random_access_iterator_tag>);
```

算法靠 `iterator_category` 选择实现：`std::distance` 对随机访问迭代器直接相减，
对其他类别则循环 `++` 计数——这就是为什么对 `list` 调 `distance` 是 O(n)。

![迭代器类别与可用算法](../docs/diagrams/iterator-hierarchy.svg)

## 指针就是迭代器

```cpp
int data[]{10, 20, 30};
int* first = data;
int* last = data + 3;
std::sort(first, last);              // 原生数组也能用 STL 算法
std::accumulate(first, last, 0);     // 60
```

```cpp
std::vector<int> v{1, 2, 3};
int* p = v.data();                   // 指向首元素的裸指针
p[1] = 20;                           // 合法，但失去边界检查
```

### 数组退化

```cpp
void f(int arr[10]);       // 实际参数类型是 int*，10 被忽略
void g(int (&arr)[10]);    // 真正的数组引用，保留大小

int a[10];
sizeof(a);                 // 40
sizeof(ptr);               // 8（指针大小）
```

数组作为函数参数会**退化**成指向首元素的指针，所以 `sizeof` 在函数里拿不到数组长度。
用 `std::array` 或 `std::span` 可以避免这个问题。

## 迭代器的算术与工具

```cpp
auto it = v.begin();
std::advance(it, 2);                  // 原地前进 2（对 list 是 O(n)）
auto it2 = std::next(v.begin(), 2);   // 返回新迭代器，不修改原迭代器
auto it3 = std::prev(v.end());        // 最后一个元素
auto n = std::distance(v.begin(), v.end());   // 元素个数
auto idx = std::distance(v.begin(), it);      // 把迭代器转成下标
```

`std::distance` 返回 `difference_type`（有符号），和 `size_t` 比较时要小心符号问题。

## 手写一个迭代器

要让自定义类型支持 range-for 与 STL 算法，需要提供 `begin()` / `end()`，返回满足迭代器协议的类型：

```cpp
class IntRange {
 public:
  class iterator {
   public:
    using iterator_category = std::input_iterator_tag;
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using pointer = void;
    using reference = int;          // 返回值，所以只能是 input iterator

    explicit iterator(int value = 0) : value_(value) {}
    int operator*() const { return value_; }
    iterator& operator++() { ++value_; return *this; }
    iterator operator++(int) { auto copy = *this; ++value_; return copy; }
    friend bool operator==(iterator a, iterator b) { return a.value_ == b.value_; }
    friend bool operator!=(iterator a, iterator b) { return !(a == b); }

   private:
    int value_ = 0;
  };

  IntRange(int first, int last) : first_(first), last_(last) {}
  iterator begin() const { return iterator(first_ < last_ ? first_ : last_); }
  iterator end() const { return iterator(last_); }

 private:
  int first_, last_;
};

for (int i : IntRange(1, 5)) std::cout << i;   // 1234
std::accumulate(IntRange(1, 11).begin(), IntRange(1, 11).end(), 0);  // 55
```

要点：

- 五个类型别名缺一不可，否则 `iterator_traits` 取不到信息；
- `operator*` 返回 `int`（值）而不是 `int&`，所以语义上是**单遍**的 `input_iterator`；
  想升级到 `forward_iterator`，必须返回真正的引用且支持多遍遍历；
- `begin()` 对「反向区间」要塌缩到 `end()`，否则 `for` 循环永远不结束（真实踩过的 bug）。

完整版本与测试见 [lab04](../labs/lab04-iterators-and-algorithms)。

## 失效

迭代器失效的规则由容器决定（详见 [05 Containers](05-containers.md)）：

- `vector`：扩容后全失效，插入/删除点之后失效；
- `deque`：中间插入全失效，两端插入只影响被删元素；
- `list` / `map` / `set`：只有被删除元素的迭代器失效；
- `unordered_*`：rehash 后全失效。

## 为什么不用下标

```cpp
template <typename Container>
void print(const Container& c) {
  for (std::size_t i = 0; i < c.size(); ++i) std::cout << c[i];   // 只对支持 [] 的容器有效
}

template <typename Container>
void print(const Container& c) {
  for (const auto& value : c) std::cout << value;                 // 对 list/set 也有效
}
```

下标把算法绑死在「随机访问 + 有 `size()`」上；迭代器只要求「能遍历」，所以能同时支持
数组、链表、树、流、甚至动态生成的序列（如 `IntRange`）。这是**泛型编程**的核心：
用最小的接口约束换取最大的复用。

## C++20 ranges 一览

```cpp
#include <ranges>

auto evens = v | std::views::filter([](int x) { return x % 2 == 0; })
               | std::views::transform([](int x) { return x * x; });

for (int x : evens) std::cout << x;      // 惰性求值，不分配新容器
```

views 是「惰性适配器」：不拷贝数据，遍历时才计算。适合表达管道式逻辑；
调试时不如显式循环直观，性能特征也需要留意（每个 view 一层间接）。

## 陷阱

- 在循环里反复调用 `v.end()`：对 `vector` 无所谓，但对某些容器/代理范围可能每次都构造对象。
  现代编译器通常能优化掉，写 `const auto end = v.end();` 也无妨。
- `erase` 之后继续用旧迭代器（`it++` 已 UB）。
- 对 `end()` 解引用：`*v.end()` 是 UB，不是「最后一个元素」。
- 把 `std::distance` 的结果赋给 `int`，大容器溢出；应该用 `std::ptrdiff_t` / `auto`。
- 混用 `iterator` 和 `const_iterator` 做比较：标准允许，但要注意模板推导出的类型不一致。

## 自测题

<details>
<summary>1. 为什么 <code>std::sort</code> 要求随机访问迭代器，而 <code>std::find</code> 不需要？</summary>

`sort` 需要「随机跳到中间、交换任意两个位置」，必须 O(1) 的 `+ n` 与下标访问；
`find` 只是从头到尾扫一遍，只需要 `++` 和解引用。接口要求越弱，能接受的容器越多。
</details>

<details>
<summary>2. <code>std::distance(list.begin(), list.end())</code> 的复杂度？</summary>

O(n)。`list` 的迭代器是双向的，不支持相减，`distance` 只能循环 `++` 计数。
`vector` 的迭代器是随机访问的，`distance` 直接相减，O(1)。
</details>

<details>
<summary>3. 自定义迭代器返回 <code>int</code> 而不是 <code>int&amp;</code>，会带来什么限制？</summary>

`*it` 得到的是临时值，不能取地址、不能赋值回容器，也无法多遍遍历同一位置的稳定引用。
按标准概念，这只能标 `input_iterator`；`forward_iterator` 及以上要求 `reference` 是真正的引用。
</details>

<details>
<summary>4. <code>int* p = v.data(); v.push_back(4); p[0]</code> 有问题吗？</summary>

有。`push_back` 可能触发扩容，旧缓冲区被释放，`p` 悬垂。即使没有扩容，`p` 也只在
`size()` 范围内有效。需要稳定地址时用 `deque`/`list`，或者先 `reserve` 足够容量。
</details>

<details>
<summary>5. 迭代器和下标，哪个更适合写泛型代码？</summary>

迭代器。下标要求容器支持 `operator[]` 且能随机访问，把 `list`、`set`、流都排除在外；
迭代器只要求「能遍历」，是 STL 算法与容器之间的最小契约。
</details>

## 延伸

- [cppreference: Iterator library](https://en.cppreference.com/w/cpp/iterator)
- [cppreference: iterator_traits](https://en.cppreference.com/w/cpp/iterator/iterator_traits)
- 配套实验：[lab04 · 迭代器与 STL 算法](../labs/lab04-iterators-and-algorithms)
