# Lab 06 · 类模板、函数模板与 const 正确性

> 对应讲次：[08 Class Templates & Const Correctness](../../notes/08-class-templates-and-const.md)、[09 Function Templates](../../notes/09-function-templates.md)
> 课内对应：Day 9「The C++ Template Factory」「Template Functions」

## 目标

写一个**真正的**泛型容器 `Matrix<T>`：

1. 同一份代码支持 `Matrix<int>`、`Matrix<double>`、`Matrix<std::string>`；
2. `const Matrix<T>&` 只能读、不能写（`operator()` / `at()` 成对重载）；
3. 用 `std::initializer_list` 构造 + 推导指引（deduction guide）让 `Matrix m(2,2,{1,2,3,4})` 自动推导类型；
4. 体会「模板在头文件里」以及「未被调用的成员函数不会被实例化」。

## 规格

接口见 [`include/matrix.hpp`](include/matrix.hpp)（header-only）。

| 成员 | 语义 |
|------|------|
| `Matrix(rows, cols, fill = T{})` | 行优先存储，全部填 `fill` |
| `Matrix(rows, cols, {…})` | 行优先初始化；元素个数不符 → `invalid_argument` |
| `rows() / cols() / size() / empty()` | 维度信息，全部 `const noexcept` |
| `operator()(r, c)` | **不检查**边界（快路径） |
| `at(r, c)` | 越界 → `std::out_of_range`，消息含行列号 |
| `operator+=` | 形状不同 → `invalid_argument` |
| `operator-()` / `transpose()` / `sum()` | 逐元素取负 / 转置 / 求和（要求 `T{}` 与 `+=`） |
| `operator==`、`operator+`、`operator<<` | 默认比较、友元加法、`Matrix(2x3)[1 2 3; 4 5 6]` |

外加两个函数模板：`clamp_value(v, lo, hi)`、`identity<T>(n)`。

## 实现提示

- 索引统一走 `index(row, col) = row * cols_ + col`：行优先（C 风格）存储，
  这样 `transpose` 的写入是跨行的，cache 不友好——但代码最直观，也最容易验证。
- `operator()` 与 `at()` 各写 `T&` / `const T&` 两个版本。**只写非 const 版**的话，
  `const Matrix&` 连读都读不了；**只写 const 版**的话，`m(0,0) = 1` 编译不过。
- `transpose()` 必须是非 const 成员并返回新对象；返回引用会指向一个已经销毁的临时对象。
- 类模板的成员函数只有在**被调用时**才实例化。所以 `Matrix<std::string>::sum()` 会编译失败
  （`std::string` 没有 `-`，但 `sum` 用的是 `+=`，其实可以），而 `Matrix<std::string>` 本身完全合法。
- 推导指引 `Matrix(std::size_t, std::size_t, std::initializer_list<T>) -> Matrix<T>;`
  让编译器能从第三个参数反推 `T`，否则必须写 `Matrix<int>(2, 2, {…})`。
- 函数模板命名为 `clamp_value` 而不是 `clamp`：`std::string` 的关联命名空间是 `std`，
  参数依赖查找（ADL）会把 `std::clamp` 也拉进重载集，导致**二义性**。这是真实踩过的坑。

## 构建与运行

```bash
cmake -S . -B build && cmake --build build -j
./build/labs/lab06-class-templates/lab06_demo
ctest --test-dir build -R lab06 --output-on-failure
```

## 验收标准

- `ctest -R lab06` 全绿；
- `Matrix(2, 2, {1, 2, 3, 4})` 推导为 `Matrix<int>`（`static_assert` 验证）；
- `decltype(view(0,0))` 在 `const Matrix<int>&` 上是 `const int&`；
- `a += wrong_shape` 抛 `invalid_argument`，`at(2,0)` 抛 `out_of_range`；
- 字符串矩阵的 `sum()` 返回 `"abc"`。

## 思考题

<details>
<summary>1. 为什么类模板通常只能写在头文件里？</summary>

模板本身不是代码，是**生成代码的配方**。编译器在看到 `Matrix<double>` 的使用点时，
必须已经掌握完整的定义才能实例化它。把定义放进 `.cpp` 会导致其他翻译单元只看到声明，
链接期找不到 `Matrix<double>::sum` 的符号。C++20 的 modules 或显式实例化
（`template class Matrix<int>;`）可以缓解，但代价是必须预先枚举所有类型。
</details>

<details>
<summary>2. <code>sum()</code> 里写 <code>T total{};</code> 而不是 <code>T total = 0;</code>，为什么？</summary>

`T total = 0` 要求 `T` 能从 `int` 构造（`std::string` 不行，`std::complex<double>` 也行但语义怪）。
`T total{}` 只要求默认构造，是模板代码里表达「零值」的通用方式。
C++20 之后还可以用 `T total = T{};`，但 `{}` 已经足够。
</details>

<details>
<summary>3. <code>const Matrix&lt;int&gt;&amp;</code> 上调用 <code>transpose()</code> 为什么可以？</summary>

`transpose()` 是 `const` 成员函数，承诺不修改 `*this`，只读取元素并构造新矩阵。
如果它没标 `const`，你就无法对只读引用转置——这正是 const 正确性的意义：
**把「不修改」写进类型**，让 const 对象可用的接口尽可能多。
</details>

<details>
<summary>4. 模板会让二进制变大吗？</summary>

会。每个用到的 `T` 都会生成一份独立的机器码（模板实例化）。`Matrix<int>` 和 `Matrix<double>`
的代码互不共享，即使逻辑完全一样。这是「零开销抽象」的另一面：运行时没有虚函数/类型擦除的开销，
代价是编译时间和代码体积。可以用显式实例化 + `extern template` 把实例化收敛到一处。
</details>
