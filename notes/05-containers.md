# 05 · Containers

> 2026 Fall 第 5 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-05-Containers.pdf)
> 一句话：容器不是「数据结构习题」，而是「复杂度 + 内存布局 + 迭代器稳定性」的三方权衡。

## 这一讲想解决什么问题

「用 `vector` 还是 `list`」不是风格问题：选错会让程序慢几十倍，或者在 `push_back` 之后
手里的迭代器突然失效。你需要能回答三个问题：

1. 这个容器在内存里长什么样（连续？节点？分段？）；
2. 每种操作的复杂度是多少；
3. 什么操作会让迭代器/引用失效。

## 全景

```text
序列容器         vector   deque   list   forward_list   array
关联容器         map   set   multimap   multiset
无序关联容器     unordered_map   unordered_set   ...
容器适配器       stack   queue   priority_queue
```

## `vector`：默认选择

```cpp
std::vector<int> v;          // size 0, capacity 0
v.reserve(100);              // 只改 capacity，不构造元素
v.push_back(1);              // size 1, capacity >= 100
v.emplace_back(2);           // 就地构造，省一次移动
v.shrink_to_fit();           // 请求把 capacity 降到 size（非强制）
```

内存布局：**一块连续的堆内存**。`size` 是已构造元素个数，`capacity` 是不重新分配时能容纳的个数。

| 操作 | 复杂度 |
|------|--------|
| `operator[]` / `at` | O(1) |
| `push_back` / `pop_back` | 摊还 O(1) |
| 中间 `insert` / `erase` | O(n)（要搬移元素） |
| `find` | O(n) |
| `reserve` | O(n)（若需要重新分配） |

扩容通常是 1.5× 或 2×：新分配一块内存，把旧元素**移动**过去，销毁旧的。
这就是「摊还 O(1)」的来源——n 次插入总共搬移 O(n) 个元素。

### 为什么默认选 `vector`

- 连续内存 → 缓存命中率高，遍历比 `list` 快一个数量级；
- 迭代器是指针，`std::sort` 可用（要求随机访问）；
- 扩容虽贵，但摊还后很便宜。**绝大多数「需要链表」的直觉都是错的**。

```cpp
// 不要这样「优化」
std::list<int> l;
for (int i = 0; i < 1000; ++i) l.push_back(i);   // 每个节点一次分配，遍历时跳内存
```

> **实测**（本机数据，脚本见 [`docs/benchmarks.md`](../docs/benchmarks.md)）：
> 遍历 200 万个 `int`，`vector` 约 0.27 ns/元素、`list` 约 7 ns/元素（约 26×）；
> 2 万次头部插入，`deque` 约 0.7 ns/次、`list` 约 36 ns/次、`vector` 约 570 ns/次。
> 数量级差距不是「实现细节」，而是选型决策。

### `push_back` vs `emplace_back`

```cpp
std::vector<std::string> v;
v.push_back(std::string("hello"));   // 构造临时 string，再移动进 vector
v.emplace_back("hello");             // 直接用 "hello" 在 vector 内存里构造，无临时对象
```

`emplace_back` 把参数完美转发给元素的构造函数。对有 `explicit` 构造、多参数构造的类型尤其方便：

```cpp
std::vector<std::pair<int, std::string>> pairs;
pairs.emplace_back(1, "one");        // 直接构造 pair
// pairs.push_back(1, "one");        // 无法编译：push_back 只接受一个参数
```

### 迭代器失效

```cpp
std::vector<int> v{1, 2, 3};
int& first = v[0];
v.push_back(4);        // 可能重新分配：first 变成悬垂引用
```

| 操作 | 失效范围 |
|------|----------|
| 扩容（`push_back` 触发） | 全部迭代器/指针/引用 |
| `insert` / `erase`（非尾部） | 插入/删除点之后的全部 |
| `reserve` | 全部（若 capacity 改变） |
| `clear` | 全部 |

安全写法：

```cpp
for (auto it = v.begin(); it != v.end();) {
  if (should_remove(*it)) {
    it = v.erase(it);     // erase 返回下一个有效迭代器
  } else {
    ++it;
  }
}

// 或者 erase-remove idiom
v.erase(std::remove_if(v.begin(), v.end(), should_remove), v.end());
```

## `deque`：分段连续

`deque` 是一组固定大小的块 + 一个中控数组。它支持 O(1) 随机访问、两端 O(1) 插入删除，
但内存不连续，遍历比 `vector` 慢，`std::sort` 仍然可用（随机访问迭代器）。

适合：需要在头部频繁插入（`push_front`）、又需要随机访问的场景。`stack` / `queue` 默认用它做底层。

## `list` / `forward_list`：节点式

```cpp
std::list<int> l{1, 2, 3};
auto it = std::next(l.begin());
l.insert(it, 9);       // O(1)：只改指针，不搬移其他元素
l.erase(it);           // O(1)
```

优点：任意位置插入删除 O(1)，且**不影响其他元素的迭代器**。
缺点：每个节点一次堆分配、额外两个指针、遍历时缓存不友好、不支持随机访问（不能用 `std::sort`，
要用成员 `sort()`）。

真正适合 `list` 的场景很少：需要把元素从容器 A 的中间「接」到容器 B 的中间（`splice`），
或者元素非常大且构造/析构代价高、需要避免搬移。**默认不要用**。

## `array`：编译期大小的栈数组

```cpp
std::array<int, 4> a{1, 2, 3, 4};
static_assert(a.size() == 4);
a.at(10);       // 抛 std::out_of_range
```

没有堆分配，`sizeof(a) == 4 * sizeof(int)`，可以 `constexpr`。适合大小固定的小数组，
替代 C 数组（不会退化成指针，自带 `size()`、迭代器、边界检查）。

## `map` / `set`：有序、基于红黑树

```cpp
std::map<std::string, int> ages;
ages["alice"] = 30;                     // 不存在则插入（值初始化）
ages.at("bob");                         // 不存在则抛 out_of_range
ages.count("carol");                    // 0 或 1
if (auto it = ages.find("dave"); it != ages.end()) use(it->second);

for (const auto& [name, age] : ages) { ... }   // 按 key 升序
```

- 所有操作 O(log n)，**遍历顺序 = key 的升序**（可预测，测试友好）；
- `operator[]` 会插入！只查询请用 `find` / `at` / `contains`（C++20）；
- key 必须可比较（默认 `operator<`），或者传入自定义比较器。

```cpp
struct CaseInsensitive {
  bool operator()(const std::string& a, const std::string& b) const {
    return std::lexicographical_compare(
        a.begin(), a.end(), b.begin(), b.end(),
        [](char x, char y) { return std::tolower(x) < std::tolower(y); });
  }
};
std::map<std::string, int, CaseInsensitive> m;
```

`set` 是只有 key 的 `map`：去重 + 有序。`multimap` / `multiset` 允许重复 key。

## `unordered_map` / `unordered_set`：哈希

```cpp
std::unordered_map<std::string, int> freq;
freq["apple"]++;                    // 均摊 O(1)
freq.reserve(1000);                 // 预留桶，减少 rehash
freq.load_factor();                 // 元素数 / 桶数
```

- 均摊 O(1) 查找，最坏 O(n)（哈希冲突严重时）；
- **遍历顺序不确定**，而且可能随 rehash 改变；
- 自定义 key 需要 `std::hash` 特化和 `operator==`。

```cpp
struct Point { int x, y; };
bool operator==(const Point& a, const Point& b) { return a.x == b.x && a.y == b.y; }

template <>
struct std::hash<Point> {
  std::size_t operator()(const Point& p) const noexcept {
    return std::hash<int>{}(p.x) * 31u + std::hash<int>{}(p.y);
  }
};
```

选择：需要有序遍历 / 范围查询 → `map`；只做点查且数据量大 → `unordered_map`；
数据量小（几百个）时两者差别可以忽略，`map` 的可预测性更值钱。

## 容器适配器

```cpp
std::stack<int> s;              // 默认底层 deque
s.push(1); s.top(); s.pop();

std::queue<int> q;              // 默认底层 deque
q.push(1); q.front(); q.pop();

std::priority_queue<int> pq;    // 默认底层 vector + 大顶堆
pq.push(3); pq.push(1); pq.top();  // 3
```

`priority_queue` 的模板参数顺序是 `<T, Container, Compare>`，小顶堆要写
`std::priority_queue<int, std::vector<int>, std::greater<int>>`。

## 怎么选：决策树

```text
需要按 key 查找？
├── 是 → 需要有序/范围查询？
│        ├── 是 → map / set
│        └── 否 → unordered_map / unordered_set
└── 否 → 需要在两端插入删除？
         ├── 是 → deque
         └── 否 → 需要在中间频繁插删且持有迭代器？
                  ├── 是 → list（先确认真的需要）
                  └── 否 → vector（默认答案）
```

## `vector<bool>` 是个特例

```cpp
std::vector<bool> flags{true, false};
bool& ref = flags[0];      // 编译错误！返回的是代理对象 std::vector<bool>::reference
auto proxy = flags[0];     // 拿到代理对象，容器销毁后悬垂
```

`vector<bool>` 按位压缩存储，`operator[]` 返回代理而非 `bool&`。需要真正的 `bool` 引用时用
`std::vector<char>` 或 `std::deque<bool>`（后者不特化）。

## 陷阱

- 在循环里 `push_back` 并且持有元素的引用/迭代器 → 扩容后悬垂。
- 用 `map::operator[]` 查询，意外插入了默认值，后续 `size()` 变大。
- 以为 `list` 插入一定比 `vector` 快：找插入位置本身是 O(n)，而 `vector` 的搬移对缓存友好，
  小对象时往往更快。
- `unordered_map` 遍历顺序依赖哈希和插入顺序，测试里断言顺序会随机失败。
- `reserve` 之后 `size()` 仍然是 0，不要直接下标访问。
- `clear()` 不释放 `capacity`；要释放用 `shrink_to_fit()` 或与空容器交换。

## 自测题

<details>
<summary>1. <code>v.reserve(100)</code> 之后 <code>v[0]</code> 合法吗？</summary>

不合法。`reserve` 只改变容量，不改变 `size()`，也没有构造任何元素。
访问 `v[0]` 是越界（UB）。要用 `resize(100)` 或 `push_back`。
</details>

<details>
<summary>2. 为什么 <code>std::sort</code> 不能用于 <code>std::list</code>？</summary>

`std::sort` 要求随机访问迭代器，而 `list` 只提供双向迭代器。`list` 有成员函数 `sort()`，
它通过改变节点指针来排序，不需要随机访问，代价是 O(n log n) 次指针操作。
</details>

<details>
<summary>3. <code>map</code> 和 <code>unordered_map</code> 的插入复杂度都是「对数/常数」，为什么大项目里更常用后者？</summary>

点查多、遍历少时，哈希的常数因子更小；但 `unordered_map` 有 rehash 抖动、缓存不友好、
遍历无序。真正的高性能场景常用「开放寻址 + 扁平存储」（如 `absl::flat_hash_map`），
而不是标准库的链式哈希。
</details>

<details>
<summary>4. 遍历 <code>vector</code> 时删除元素，为什么不能写 <code>v.erase(it); ++it;</code>？</summary>

`erase` 之后 `it` 已经失效，`++it` 是 UB，而且会跳过下一个元素。正确写法是
`it = v.erase(it);`——`erase` 返回被删元素之后的迭代器。
</details>

<details>
<summary>5. 什么时候 <code>deque</code> 比 <code>vector</code> 合适？</summary>

需要频繁在**头部**插入/删除，同时又需要随机访问。`deque` 两端插入都是 O(1) 且不搬移已有元素；
`vector` 的 `push_front` 是 O(n)。代价是内存不连续、遍历稍慢、迭代器更复杂。
</details>

## 延伸

- [cppreference: Containers library](https://en.cppreference.com/w/cpp/container)
- [cppreference: Iterator invalidation](https://en.cppreference.com/w/cpp/container#Iterator_invalidation)
- 配套实验：[lab03 · 容器选型](../labs/lab03-containers)
