# 00 · 现代 C++ 速查表

> 这一篇不是某一讲的笔记，而是全课程的「索引」：忘了某个语法/复杂度/规则时先来这里。

## 1. 编译与运行

```bash
g++ -std=c++20 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined main.cpp -o main
clang++ -std=c++20 -Wall -Wextra -Wpedantic main.cpp -o main
```

| 阶段 | 产物 | 常见错误 |
|------|------|----------|
| 预处理 | `.i` | `#include` 找不到、宏展开异常 |
| 编译 | `.s` / `.o` | 语法错误、类型错误、模板实例化失败 |
| 链接 | 可执行文件 | `undefined reference`（声明了没定义）、重复定义 |

`-std=c++20` 指定标准；`-I<dir>` 加头文件搜索路径；`-L<dir> -l<name>` 加库。
`-fsanitize=address,undefined` 是 C++ 学习阶段最值得开的两项检查。

## 2. 类型与初始化

```cpp
int a = 42;         // copy-init
int b(42);          // direct-init
int c{42};          // list-init（推荐：拒绝窄化）
int d{};            // 值初始化 -> 0
auto e = 42;        // int
auto f = 42u;       // unsigned int
decltype(a) g = 0;  // int
constexpr int k = 8;  // 编译期常量

std::vector<int> v{3, 1, 2};  // 3 个元素
std::vector<int> w(3, 1);     // 3 个 1
```

| 写法 | 危险点 |
|------|--------|
| `int x;` | 未初始化（局部变量），读到不确定值 |
| `int x = 3.9;` | 窄化，`x == 3`，编译器只给 warning |
| `int x{3.9};` | 编译错误（好事） |
| `T x();` | 这是函数声明（most vexing parse），不是对象 |

## 3. 引用与指针

```cpp
int value = 1;
int& ref = value;          // 必须绑定，之后不能改绑
const int& cref = 42;      // 绑定临时对象，生命周期延长到 cref 结束
int* ptr = &value;         // 可为 nullptr，可改指向
int* const cp = &value;    // 指针本身 const
const int* pc = &value;    // 指向 const int

void f(int& out);          // 输出参数
void g(const std::string& s);  // 只读、避免拷贝
```

`sizeof(int&) == sizeof(int)`；引用不是对象，没有地址（`&ref` 得到的是被引用对象的地址）。

## 4. 容器复杂度

| 容器 | 随机访问 | 尾插 | 中间插入/删除 | 查找 | 迭代器失效 |
|------|----------|------|----------------|------|------------|
| `vector` | O(1) | 摊还 O(1) | O(n) | O(n) | 扩容后全部失效 |
| `deque` | O(1) | O(1) | O(n) | O(n) | 中间插入全失效；两端插入仅迭代器失效 |
| `list` | ✗ | O(1) | O(1) | O(n) | 仅被删元素失效 |
| `array` | O(1) | — | — | O(n) | — |
| `map` / `set` | ✗ | — | O(log n) | O(log n) | 仅被删元素失效 |
| `unordered_map` | ✗ | — | 均摊 O(1) | 均摊 O(1) | rehash 后全部失效 |
| `stack` / `queue` | — | — | — | — | 底层容器决定 |

选择顺序：默认 `vector` → 需要按 key 查找用 `unordered_map`/`map` → 需要有序遍历用 `map`/`set`
→ 需要频繁中间插删且已持有迭代器才考虑 `list`。

## 5. 迭代器类别

| 类别 | 能力 | 例子 |
|------|------|------|
| input | 单遍读，`++` | `istream_iterator` |
| forward | 多遍读 | `forward_list`、自定义范围 |
| bidirectional | `--` | `list`、`map` |
| random access | `+ n`、`[]`、比较 | `vector`、`deque`、指针 |
| contiguous (C++20) | 内存连续 | `vector`、`array`、`string` |

```cpp
for (auto it = v.begin(); it != v.end(); ++it) use(*it);
std::distance(v.begin(), v.end());   // O(1) for random access, O(n) otherwise
std::advance(it, 3);                 // 原地前进
```

## 6. 常用算法

```cpp
#include <algorithm>
#include <numeric>

std::sort(v.begin(), v.end());                        // O(n log n)，不稳定
std::stable_sort(v.begin(), v.end(), cmp);            // 稳定
std::find(v.begin(), v.end(), 42);
std::find_if(v.begin(), v.end(), [](int x) { return x > 10; });
std::count_if(v.begin(), v.end(), pred);
std::any_of / all_of / none_of
std::transform(in.begin(), in.end(), out.begin(), fn);
std::accumulate(v.begin(), v.end(), 0);               // 注意初值类型
std::partial_sort(v.begin(), v.begin() + k, v.end()); // Top-K
std::unique(v.begin(), v.end());                      // 只挪不删，要配合 erase
std::remove_if(v.begin(), v.end(), pred);             // 同上
std::lower_bound / upper_bound                        // 要求已排序
```

比较器必须是**严格弱序**：`comp(x, x) == false`，且传递。写 `>=` 会 UB。

## 7. 类与特殊成员函数

```cpp
class Widget {
 public:
  Widget() = default;                                 // 默认构造
  Widget(const Widget&) = default;                    // 拷贝构造
  Widget(Widget&&) noexcept = default;                // 移动构造
  Widget& operator=(const Widget&) = default;         // 拷贝赋值
  Widget& operator=(Widget&&) noexcept = default;     // 移动赋值
  ~Widget() = default;                                // 析构
};
```

| 你声明了… | 编译器还会生成… | 备注 |
|-----------|------------------|------|
| 任何构造函数 | 默认构造不再生成 | — |
| 析构函数 | 移动操作不再生成，拷贝仍生成 | 移动退化成拷贝，Rule of Five 的由来 |
| 拷贝构造 或 拷贝赋值 | 移动操作不再生成 | 同上 |
| 移动构造 或 移动赋值 | 拷贝操作被删除，另一个移动操作也不生成 | 想两者都有需显式 `= default` |

**Rule of Zero**：能不写就不写；**Rule of Five**：管理资源时五个一起写；
**Rule of Three**：C++11 之前的说法（析构 + 拷贝构造 + 拷贝赋值）。

## 8. 模板

```cpp
template <typename T>            // 类型参数
T max_of(const T& a, const T& b) { return a < b ? b : a; }

template <typename T, std::size_t N>   // 非类型参数
struct Array { T data[N]; };

template <typename... Ts>        // 可变参数
void print(const Ts&... args) { ((std::cout << args << ' '), ...); }

template <typename T>
concept Addable = requires(T a, T b) { a + b; };   // C++20 concept

template <Addable T>
T add(T a, T b) { return a + b; }
```

## 9. 所有权

| 表达 | 类型 | 何时用 |
|------|------|--------|
| 独占所有权 | `std::unique_ptr<T>` | 默认选择，可移动不可拷贝 |
| 共享所有权 | `std::shared_ptr<T>` | 多个对象共同持有生命周期 |
| 观察（不拥有） | `T*` / `T&` / `weak_ptr<T>` | 函数参数、缓存 |
| 可选值 | `std::optional<T>` | 可能没有值，且值不大 |
| 多态返回值 | `std::unique_ptr<Base>` | 工厂函数 |

```cpp
auto p = std::make_unique<Widget>(args);      // 优于 unique_ptr(new ...)
auto s = std::make_shared<Widget>(args);      // 一次分配，控制块同块内存
std::weak_ptr<Widget> w = s;                  // 不增加引用计数
if (auto locked = w.lock()) locked->use();    // 使用前必须 lock
```

## 10. 值类别与移动

```cpp
std::move(x)      // 等价于 static_cast<T&&>(x)：只是类型转换，不移动任何东西
std::forward<T>(x)// 在模板中保持实参的值类别
```

| 表达式 | 类别 |
|--------|------|
| 具名变量、`*p`、`a[i]` | lvalue |
| `std::move(x)`、临时对象的成员 | xvalue |
| `42`、`f()` 返回非引用 | prvalue |

移动构造应标 `noexcept`，否则 `vector` 扩容会退化成拷贝。

## 11. 常见 UB 清单

- 解引用空指针/悬垂指针、越界访问 `vector`（`operator[]` 不检查）
- 有符号整数溢出
- 读未初始化变量
- 同一表达式里多次修改同一变量（`i = i++`）
- 让 `std::string` 的 `c_str()` 指针在字符串修改后继续使用
- 返回局部变量的引用/指针
- 多线程无同步地读写同一对象（数据竞争）

## 12. 参考资料

- cppreference：<https://en.cppreference.com/w/>
- C++ Core Guidelines：<https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines>
- compiler explorer：<https://godbolt.org/>（看模板展开与优化结果）
