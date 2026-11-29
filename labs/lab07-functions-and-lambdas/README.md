# Lab 07 · 函数、函数对象与 Lambda

> 对应讲次：[10 Functions & Lambdas](../../notes/10-functions-and-lambdas.md)
> 课内对应：Day 10「Give a search algorithm a brain, capture a secret threshold, sort names your way」

## 目标

把「可调用对象」这一族东西串起来：

1. lambda 只是「带 `operator()` 的匿名类」的语法糖；
2. 按值捕获是**快照**，按引用捕获可能**悬垂**；`mutable` 去掉闭包的 const；
3. `std::function` 是类型擦除（有间接调用成本），模板参数是零成本泛型；
4. 比较器必须满足**严格弱序**（strict weak ordering），否则 `sort` 会越界。

## 规格

接口见 [`include/search.hpp`](include/search.hpp)。

| 函数 | 要求 |
|------|------|
| `filter_words(words, predicate)` | 接收 `std::function<bool(const string&)>`，用 `copy_if` 实现 |
| `sort_by_length(words)` | **稳定**排序（等长保持原顺序），按长度升序 |
| `word_frequencies(words)` | `map<string,int>` |
| `top_k(counts, k)` | 次数降序、同次数名字升序；最多 k 个；`k=0` 返回空 |
| `apply_all(values, fn)` | **模板**，接收任意可调用对象，返回 `vector<int>` |
| `make_multiplier(factor)` | 返回 `std::function<int(int)>`，值捕获，可安全逃逸作用域 |
| `make_counter(start)` | 返回**有状态**闭包，每次调用返回旧值再自增 |

## 实现提示

```cpp
auto add = [x](int y) { return x + y; };

// 等价于
struct Add {
  int x;
  int operator()(int y) const { return x + y; }
};
```

- 默认捕获 `[=]` / `[&]` 在成员函数里会顺带捕获 `this`，容易写出悬垂指针；
  显式列出捕获项（`[min_length]`、`[&count]`）永远更安全，也更能表达意图。
- `make_counter` 必须 `mutable`：闭包的 `operator()` 默认是 `const` 的，
  不加 `mutable` 改不了捕获的 `count`。
- `top_k` 用 `partial_sort`（O(n log k)）而不是全排序；比较器写成
  「次数不同按次数降序，否则按名字升序」，这是严格弱序。
- 常见错误比较器 `return a.second >= b.second;` 违反 irreflexivity（`comp(x,x)` 必须为 false），
  在 libstdc++ 上会触发 `__debug` 断言或直接段错误。
- `apply_all` 用模板而不是 `std::function`：lambda 的类型是**独有的匿名类型**，
  模板能把它内联；`std::function` 需要一次间接调用，还可能为捕获的数据分配堆内存。

## 构建与运行

```bash
cmake -S . -B build && cmake --build build -j
./build/labs/lab07-functions-and-lambdas/lab07_demo
ctest --test-dir build -R lab07 --output-on-failure
```

## 验收标准

- `ctest -R lab07` 全绿；
- 按值捕获后修改外部变量，闭包结果不变；
- `make_counter(5)` 连续调用返回 `5, 6, 7`，两个计数器互不影响；
- `top_k` 在次数相同时按字母序；
- `sort_by_length` 对等长单词保持输入顺序。

## 思考题

<details>
<summary>1. 为什么返回 lambda 时不能按引用捕获局部变量？</summary>

lambda 对象只保存一个引用，函数返回后局部变量已销毁，引用悬垂。
调用它属于未定义行为——可能"看起来正常"，也可能在开优化后崩溃。
按值捕获（或 init-capture `[x = std::move(local)]`）把数据搬进闭包，生命周期就跟着闭包走。
</details>

<details>
<summary>2. <code>std::function</code> 的开销具体在哪？</summary>

三部分：(a) 调用通过虚函数/函数指针间接进行，难以内联；(b) 捕获数据超过小对象缓冲区时堆分配；
(c) 构造/拷贝可能分配内存。模板参数则在编译期确定类型，调用可以直接内联，通常零开销。
经验法则：**接口边界**用 `std::function`（可以存进容器、跨编译单元），**热路径**用模板。
</details>

<details>
<summary>3. 比较器写成 <code>a.second &gt;= b.second</code> 会怎样？</summary>

违反严格弱序：要求 `comp(a, a) == false`，而 `>=` 对自身返回 true。`std::sort` 依赖这个前提，
可能读越界、死循环或产生未定义行为。正确写法是先判不等再比较：
`if (a.second != b.second) return a.second > b.second;`。
</details>

<details>
<summary>4. <code>[=]</code> 捕获的是「值」还是「引用」？</summary>

按值，但**捕获的是变量被拷贝那一刻的值**；对指针来说拷贝的是指针本身（仍指向同一对象）。
在成员函数里 `[=]` 会捕获 `this` 指针，所以 `[=]` 并不意味着「安全」。
C++20 起可以用 `[=, this]` 明确表达「我要 this」，`[*this]` 则拷贝整个对象。
</details>

<details>
<summary>5. 为什么 <code>apply_all</code> 的 <code>fn</code> 按值传参？</summary>

lambda 通常很小（几个捕获变量），按值传参让编译器完全掌握类型、便于内联；
按 `const&` 也不会错，但对小对象反而是多一层间接。对大 functor 或需要保留状态的情况，
按值传参 + `std::move` 进闭包更合适。
</details>
