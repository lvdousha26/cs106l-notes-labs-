# Lab 04 · 迭代器与 STL 算法

> 对应讲次：[06 Iterators & Pointers](../../notes/06-iterators-and-pointers.md)
> 课内对应：Day 6「Five multiple-choice questions and two short coding activities」

## 目标

1. 手写一个满足 `input_iterator` 契约的迭代器，并让它直接被 STL 算法接受；
2. 用算法（`accumulate` / `find` / `sort` / `unique` / `adjacent_find`）替代手写循环；
3. 理解 `iterator_traits`、`std::distance` 以及「半开区间 `[begin, end)`」的约定。

## 规格

接口见 [`include/range_algorithms.hpp`](include/range_algorithms.hpp)。

### `IntRange(first, last)`

表示整数区间 `[first, last)`，要求：

```cpp
for (int i : IntRange(1, 4)) std::cout << i;        // 123
std::accumulate(IntRange(1, 11).begin(), IntRange(1, 11).end(), 0);  // 55
std::find(r.begin(), r.end(), 15) != r.end();        // 能工作
```

- `size()`：`last > first` 时为 `last - first`，否则为 0；
- 只支持单遍遍历（`input_iterator`）：`*it` 返回 `int` 值而不是引用。

### 其余接口

| 函数 | 行为 |
|------|------|
| `parse_int_list("1, 2,3")` | 逗号或空白分隔，任何非法 token 抛 `invalid_argument` |
| `read_ints(istream&)` | 用 `istream_iterator` 读到第一个非整数为止 |
| `sum_of_squares(v)` | `accumulate` + lambda |
| `sorted_unique(v)` | 就地排序去重后**返回**（按值传参 → 可以 `std::move` 进来） |
| `has_duplicate(v)` | 拷贝 + 排序 + `adjacent_find` |
| `collect_if(first, last, pred)` | 返回 `vector<iter_value_t<It>>` |
| `indices_where(v, pred)` | 用 `std::distance` 算下标 |

## 实现提示

- 迭代器必须提供五个类型别名（`iterator_category` / `value_type` / `difference_type` /
  `pointer` / `reference`），否则 `std::iterator_traits` 取不到信息，算法编译失败。
- `operator*` 返回**值**意味着「解引用得到的临时对象不能取地址」，
  这正对应 `input_iterator` 的单遍语义；想升级成 `forward_iterator` 就必须返回真正的引用。
- `std::unique` 只把不重复的元素往前挪，**不改变 size**，所以必须配合 `erase`。
- `parse_int_list` 用 `std::from_chars`：它不分配、不抛异常、不受 locale 影响，
  比 `std::stoi` 更适合解析。它成功时返回 `ptr`（停止位置），失败返回 `errc`。
- `has_duplicate` 故意接收 const 引用并内部拷贝：调用方不需要交出所有权，
  代价是 O(n) 额外空间。如果允许修改入参，可以去掉这次拷贝。

## 构建与运行

```bash
cmake -S . -B build && cmake --build build -j
./build/labs/lab04-iterators-and-algorithms/lab04_demo "3, -1, 4, -1, 5, 9, 2, 6, 5"
ctest --test-dir build -R lab04 --output-on-failure
```

## 验收标准

- `ctest -R lab04` 全绿；
- `std::accumulate(IntRange(1, 11).begin(), ..., 0) == 55`；
- `IntRange(5, 5)` 与 `IntRange(5, 1)` 的循环体执行 0 次；
- `parse_int_list("12abc")` 抛 `std::invalid_argument`。

## 思考题

<details>
<summary>1. 为什么 <code>std::unique</code> 之后一定要 <code>erase</code>？</summary>

`unique` 只做「把保留的元素依次前移」，返回新的逻辑尾迭代器，容器的 `size()` 不变。
尾部残留的是被移走的元素（值未指定）。不 `erase` 的话，那些「幽灵元素」仍会被遍历到。
这是 erase-remove idiom 存在的原因。
</details>

<details>
<summary>2. <code>std::distance</code> 对 <code>IntRange::iterator</code> 是 O(n)，对 <code>vector::iterator</code> 是 O(1)，为什么？</summary>

`distance` 根据 `iterator_category` 分派：随机访问迭代器直接做 `last - first`；
输入迭代器只能一次次 `++` 并计数。给自定义迭代器标注正确的 category 既是性能信息，
也是算法选择实现的依据（例如 `std::sort` 只接受随机访问迭代器）。
</details>

<details>
<summary>3. 半开区间 <code>[begin, end)</code> 相比闭区间好在哪？</summary>

空区间可以自然表示成 `begin == end`，不需要「空」的特例；
循环条件是统一的 `it != end`；`size()` 就是 `end - begin`；
把一个区间切成两半也不会出现「中间元素算谁的」的问题。
</details>

<details>
<summary>4. 如果把 <code>collect_if</code> 的返回类型写成 <code>std::vector&lt;int&gt;</code> 会怎样？</summary>

对 `vector<string>` 调用就编译失败了。用 `std::iter_value_t<InputIt>` 让返回类型跟着迭代器走，
函数才能真正泛型化——这正是模板 + 类型推导把「算法」和「容器」解耦的方式。
</details>
