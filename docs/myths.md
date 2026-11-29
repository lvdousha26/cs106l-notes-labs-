# 20 个常见误解（每条都能被证伪）

> 这份清单只收「听起来合理、但事实相反」的说法。每一条都给出**可验证的依据**——
> 要么是仓库里的测试，要么是可直接运行的代码，要么是实测数据。
> 文中 `labXX` 均指本仓库的 [`labs/`](../labs) 目录，实测数据见 [`benchmarks.md`](benchmarks.md)。

---

## 1. `std::move` 会移动对象

它只是一个 `static_cast<T&&>`，**不碰任何字节**。真正发生转移，是在随后调用的移动构造/移动赋值里。

```cpp
std::string a = "hello";
std::string b = std::move(a);   // 这一行才发生转移（调用移动构造）
// a 现在「有效但未指定」，通常是空的
```

> 证据：[`lab08`](../labs/lab08-special-member-functions) 用计数器把「构造/拷贝/移动」分开统计；
> `reset_stats()` 之后单独调 `std::move(a)` 不会让 `move_count` 增加，只有构造 `b` 才会。

## 2. `reserve` 之后就可以用下标访问

`reserve` 只改 `capacity`，不改 `size`，也没有构造任何元素。

```cpp
std::vector<int> v;
v.reserve(100);
v[0] = 1;        // UB：size() 仍然是 0
```

> 证据：[`bench/bench_main.cpp`](../bench/bench_main.cpp) 的 `growth` 组把 `reserve` 单独测了一遍：
> 它省的是「重复分配 + 搬移」，不是「跳过构造」。

## 3. `map::operator[]` 只是查询

不存在的 key 会被**插入**并值初始化为 0，`size()` 随之变大。只查询请用 `find` / `at` / `contains`。

```cpp
std::map<std::string, int> m{{"a", 1}};
if (m["b"] == 0) { /* ... */ }   // m.size() 变成 2 了
```

> 证据：[`lab03`](../labs/lab03-containers) 的 `summarize()` 正是**故意**利用这个行为做累加器；
> 测试 `Containers.SummarizeAccumulates` 与 README 的「陷阱」一节都标注了这一点。

## 4. `vector<bool>` 和普通 `vector` 一样

它是全特化版本，按位压缩存储，`operator[]` 返回代理对象而不是 `bool&`。

```cpp
std::vector<bool> flags{true};
bool& ref = flags[0];        // 编译错误
auto proxy = flags[0];       // 代理对象：容器销毁后悬垂
```

> 证据：`static_assert(std::is_same_v<decltype(flags[0]), std::vector<bool>::reference>)` 一行即可确认。

## 5. 移动构造一定比拷贝快

没有资源可转移时，移动和拷贝一样贵：`std::array<int, 4>` 要逐元素移动；短 `std::string` 走 SSO，
移动退化成复制那十几个字节。

> 证据：[`benchmarks.md`](benchmarks.md) 的 `string` 组：长度 15 的字符串拷贝约 2.7 ns/个，
> 长度 16 跳到约 29 ns/个（约 11×）——跨过 SSO 边界才需要堆分配。

## 6. `noexcept` 只是文档注释

它改变**标准库的行为**：`std::vector` 扩容用 `move_if_noexcept`，移动构造不标 `noexcept` 就退化成拷贝。

> 证据：`bench` 的 `noexcept-move` 组，两类元素各 10 万次 `emplace_back`：
> 不标 `noexcept` 的一组在扩容时执行的是拷贝，耗时约 2.2×。

## 7. `std::endl` 就是换行

`endl` = 写 `'\n'` + `flush()`。循环里用它，每行都触发一次设备刷新。

```cpp
for (int i = 0; i < 100000; ++i) std::cout << i << '\n';    // 快
for (int i = 0; i < 100000; ++i) std::cout << i << std::endl; // 慢一个数量级
```

> 证据：C++ 标准对 `endl` 的定义就是 `os.put('\n'); os.flush();`；见 [cppreference](https://en.cppreference.com/w/cpp/io/manip/endl)。

## 8. 模板函数会参与隐式类型转换

模板**推导阶段不做转换**：`max_of(3, 7.0)` 会因为同一个 `T` 被推导成 `int` 和 `double` 而失败。

```cpp
template <typename T> T max_of(T a, T b);
max_of(3, 7.0);           // 错误：推导冲突
max_of<double>(3, 7.0);   // 显式指定后，3 才被转换成 double
```

> 证据：[`notes/09`](../notes/09-function-templates.md)「推导规则」一节；`lab06` 的 `clamp_value` 同样依赖这一点。

## 9. `const` 成员函数绝对不能修改对象

`mutable` 成员可以在 `const` 成员函数里修改，用于缓存、计数器、互斥锁。

```cpp
class Cache {
 public:
  int get() const {
    if (!loaded_) {
      value_ = load();      // 修改 mutable 成员：const 成员函数里合法
      loaded_ = true;
    }
    return value_;
  }

 private:
  mutable bool loaded_ = false;
  mutable int value_ = 0;
};
```

> 证据：`lab05` 的 `Account::live_accounts()` 用 `inline static` 而非 `mutable` 做计数，
> 是为了说明「静态状态属于类，不属于对象」；两者解决的是不同问题。

## 10. 返回 `const T&` 总比返回值好

绑定到局部变量就是悬垂引用；而且按值返回有 RVO，往往零成本。

```cpp
const std::string& bad() { return std::string("local"); }  // 悬垂
std::string good() { return std::string("local"); }        // C++17 保证省略拷贝
```

> 证据：[`notes/03`](../notes/03-initialization-and-references.md) 的「生命周期延长」一节列出了四种情形，
> 其中「绑定临时对象的成员」并不延长。

## 11. `list` 插入一定比 `vector` 快

找到插入位置本身就是 O(n)，而每个节点还要单独 `new`。小对象、顺序访问时 `vector` 通常更快。

> 证据：[`benchmarks.md`](benchmarks.md) 的 `front-insert` 组：2 万次头部插入，
> `deque` 约 0.7 ns/次、`list` 约 36 ns/次（约 50×）、`vector` 约 570 ns/次（约 780×，
> 因为每次插入都要搬移全部元素）。

## 12. 数组作为参数会保留大小

数组参数会退化成指向首元素的指针，`sizeof` 拿到的是指针大小。

```cpp
void f(int arr[10]);        // 实际类型是 int*
template <std::size_t N> void g(int (&arr)[N]);   // 真正的数组引用，保留 N
```

> 证据：[`notes/06`](../notes/06-iterators-and-pointers.md)「数组退化」；`IntRange` 的 `size()` 是同样的道理——
> 大小必须由类型或对象携带，不能指望「传参时自动带上」。

## 13. `switch` 必须写 `default`

对 `enum class` 覆盖全部枚举值时，`default` 反而会掩盖「新增枚举值忘记处理」的错误。

```cpp
switch (level) {
  case LogLevel::Debug: ...
  case LogLevel::Info: ...
  case LogLevel::Warning: ...
  case LogLevel::Error: ...
}   // 不加 default：新增枚举值时 -Wswitch 立刻报错
```

> 证据：本仓库的 `to_string(LogLevel)` 为了演示**保留了** `default`，代价是那一行永远不执行——
> `safety.cpp` 98.9%、`card.cpp` 97.3% 的缺口正是这些 `default` 分支。这不是漏测，
> 而是「写了 `default` 就要接受编译器不再提醒你」的具体代价。

## 14. 拷贝赋值「先 delete 再 new」也可以

那样一旦 `new` 抛异常，对象就处于半销毁状态。copy-and-swap 提供强异常安全。

```cpp
String& operator=(const String& other) {
  String copy(other);   // 可能抛：*this 还没变
  swap(copy);           // noexcept
  return *this;
}
```

> 证据：[`lab08`](../labs/lab08-special-member-functions) 的 `String` 就是这种写法；
> 测试覆盖了自赋值（`b = alias`）与自移动（`c = std::move(alias)`）。

## 15. 被移动后的对象是空的

标准只保证「有效但未指定」：可以析构、可以赋值，但不能假设内容。

```cpp
std::string s = "hello";
std::string t = std::move(s);
s.size();      // 合法调用，返回值未指定（libstdc++ 通常是 0）
```

> 证据：[`notes/14`](../notes/14-move-semantics.md)「移后状态」；`lab08` 的测试只断言 `empty()` 与可重新赋值，
> 没有断言「一定为空」——那会是过强的假设。

## 16. `std::function` 和 lambda 性能一样

`std::function` 是类型擦除：一次间接调用 + 捕获超限时的堆分配，通常无法内联。

> 证据：[`benchmarks.md`](benchmarks.md) 的 `sort` 组：20 万整数排序，lambda 约 7.9 ms，
> 函数指针约 11.3 ms（约 1.4×）——间接调用连一次排序都能拖慢三成。

## 17. `string_view` 可以放心存起来

它不拥有数据，只是「指针 + 长度」。源字符串销毁/修改后就悬垂。

```cpp
std::string_view view = std::string("temp");   // 临时对象在本行末销毁
std::cout << view;                             // UB
```

> 证据：`lab02` 的 `trim` 返回 `std::string` 而不是 `string_view`，就是为了不把生命周期问题
> 传染给调用方；`count_words` 内部使用 `string_view` 只在单次调用内有效。

## 18. `shared_ptr` 是线程安全的

引用计数的增减是原子的，但**对象本身**的读写没有任何同步。

```cpp
auto p = std::make_shared<Counter>();
// 两个线程同时 p->value++ 仍然是数据竞争
```

> 证据：标准只对控制块的操作做原子性保证（[util.smartptr.shared.atomic]），
> 对象访问需要你自己加锁。

## 19. 基类的析构函数会自动变成虚函数

不会。多态基类必须显式写 `virtual ~Base()`，否则通过基类指针 `delete` 只调用基类析构。

> 证据：`lab09` 的 `Directory` 不是多态基类（没有虚函数），因此不需要虚析构；
> 这两件事经常被混为一谈——「有虚函数」才需要虚析构，不是「有继承」就需要。

## 20. 未定义行为最多让程序崩溃

UB 的真实表现是：测试时一切正常，开 `-O2` 后结果错乱，换编译器后行为又变。

> 证据：`lab04` 的 `IntRange(5, 1)` 一开始是死循环（`begin()` 没有塌缩到 `end()`），
> 在 GCC 下靠 `int` 溢出「侥幸」退出——那已经是 UB。修复方式见
> [`range_algorithms.hpp`](../labs/lab04-iterators-and-algorithms/include/range_algorithms.hpp) 的注释。

---

## 怎么自己复核

```bash
python scripts/verify.py          # 编译 + 9 组测试 + 链接检查
python scripts/bench.py           # 重新测一遍所有性能数字
python scripts/coverage.py        # 重新算覆盖率
```

三条命令都会在 `logs/` 留下带时间戳的日志，方便你对比不同机器/不同标准库的结果。
