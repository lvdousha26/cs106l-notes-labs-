# 01 · Welcome!

> 2026 Fall 第 1 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-01-Welcome.pdf)
> 一句话：这门课讲的不是「C++ 语法」，而是「C++ 为什么长这样」。

## 这一讲想解决什么问题

多数人学 C++ 的路径是：先学 C 的语法，再背 STL 的接口，最后被模板报错劝退。
CS106L 的路线相反——先建立**心智模型**：

1. C++ 是「零开销抽象」的语言：你用的每一个高级特性，都应该能说清它编译成什么；
2. C++ 把「值语义」当作默认：对象可以被拷贝、被赋值，拷贝意味着什么由你定义；
3. C++ 的资源管理是**确定性的**：没有 GC，析构函数在确定的作用域结束时运行。

后面 15 讲都在展开这三句话。

## C++ 的编译模型

一个 `.cpp` 文件要变成可执行文件，经过四个阶段：

```text
main.cpp ──预处理──> main.i ──编译──> main.s ──汇编──> main.o ──链接──> a.out
          展开 #include        生成汇编        机器码        合并符号
          展开宏
```

这解释了 C++ 项目的两个基本约定：

- **声明放头文件，定义放源文件**。头文件被 `#include` 到多个翻译单元（translation unit），
  所以里面只能放「可以重复出现」的东西：函数声明、类定义、`inline` 函数、模板。
- **链接错误和编译错误是两类问题**。`undefined reference to 'foo()'` 说明声明有了、定义没有
  （忘了编译某个 `.cpp`，或者签名不一致）；而「重复定义」说明定义被放进了头文件。

```cpp
// math.hpp
#pragma once                 // 或者 include guard，防止同一翻译单元重复展开
int add(int a, int b);       // 声明：只告诉编译器「有这么个函数」

// math.cpp
#include "math.hpp"
int add(int a, int b) { return a + b; }   // 定义：只在这里出现一次

// main.cpp
#include "math.hpp"
int main() { return add(1, 2); }
```

```bash
g++ -std=c++20 main.cpp math.cpp -o app     # 两个 .cpp 一起编译链接
```

### 单一定义规则（ODR）

- 变量、函数、类成员函数：整个程序只能有**一个**定义；
- 类定义、`inline` 函数、模板：可以出现在多个翻译单元，但必须**逐字相同**；
- 违反 ODR 时编译器常常不报错，链接器报「重复符号」或者运行时行为诡异。

## 从 Hello World 看 C++ 的语法噪音

```cpp
#include <iostream>

int main() {
  std::cout << "Hello, CS106L!" << std::endl;
  return 0;
}
```

逐块拆开：

| 片段 | 含义 |
|------|------|
| `#include <iostream>` | 预处理指令，把标准库的流声明粘进来 |
| `int main()` | 程序入口，返回 `int`；`return 0` 表示成功 |
| `std::cout` | 标准输出流对象，`std` 是命名空间 |
| `<<` | 重载过的左移运算符，在这里是「往流里写」 |
| `std::endl` | 换行 **并 flush**（`'\n'` 只换行，不 flush） |

命名空间的三个层次：

```cpp
using namespace std;        // 污染全局命名空间，头文件里绝对不要写
using std::cout;            // 只引入一个名字，可接受
std::cout << "explicit";    // 最明确，库代码的写法
```

## `iostream` 与 `printf` 的取舍

```cpp
std::printf("%d %.2f\n", 42, 3.14159);   // 格式化字符串，类型不安全
std::cout << 42 << ' ' << 3.14159 << '\n';  // 类型安全，运算符可重载
```

`printf` 的问题：格式串和参数类型不匹配是**运行时**错误（`%d` 传 `double` 是 UB），
而且无法为自定义类型扩展。`iostream` 的问题是啰嗦、默认格式化能力弱（C++20 的 `std::format`
补上了这块）。CS106L 用 `iostream`，因为它是「运算符重载 + 类型安全」的范例。

## 标准版本与工具链

| 标准 | 关键特性 |
|------|----------|
| C++11 | `auto`、lambda、移动语义、`nullptr`、`unique_ptr` |
| C++14 | 泛型 lambda、变量模板 |
| C++17 | 结构化绑定、`if constexpr`、`optional`/`variant`、`string_view`、保证的拷贝省略 |
| C++20 | concepts、ranges、`<=>`、`std::format`、协程 |
| C++23/26 | `expected`、`print`、`flat_map`、契约（逐步落地） |

本仓库统一用 **C++20**，因为它是「现代特性齐全 + 编译器支持稳定」的甜点版本。

```bash
g++ --version            # 需要 GCC >= 11
clang++ --version        # 需要 Clang >= 14
cmake --version          # >= 3.16
```

## 怎么读编译器报错

模板报错动辄上百行，阅读顺序是**从下往上**：

```text
error: no matching function for call to 'sort(std::vector<int>::iterator, ...)'
note: candidate template ignored: deduced conflicting types for parameter '_RAIter'
```

1. 先看第一条 `error:`（不是 `note:`）；
2. 找「required from here」定位到自己的代码行；
3. `note: candidate ... ignored` 说明模板推导失败，通常是自己传错了类型；
4. 实在读不懂，把报错首行贴进搜索，或者用 [godbolt](https://godbolt.org/) 切到更短的例子。

## 陷阱

- **不要**在头文件里写 `using namespace std;`——它会污染所有包含它的翻译单元。
- `std::endl` 每次都 flush，循环里打印十万行时比 `'\n'` 慢一个数量级。
- 忘记 `return 0` 在 `main` 里是合法的（隐式返回 0），但其他函数不是。
- 编译命令里 `.cpp` 少了任何一个，都会得到 `undefined reference`，而不是「没编译」的提示。

## 自测题

<details>
<summary>1. 为什么函数定义不能直接写在头文件里？</summary>

因为头文件会被多个翻译单元包含，每个 `.cpp` 都会生成一份定义，链接时违反 ODR
（除非加上 `inline`，它告诉链接器「多份相同定义可以合并」）。类内定义的成员函数
默认就是 `inline`，所以可以写在头文件里。
</details>

<details>
<summary>2. <code>'\n'</code> 和 <code>std::endl</code> 的区别？</summary>

`'\n'` 只写入换行符，是否真正输出到设备由缓冲区决定；`std::endl` 写入换行符后立刻
`flush()`。交互式程序希望立即看到输出时用 `endl`，批量输出时用 `'\n'`。
</details>

<details>
<summary>3. 为什么说 C++ 是「零开销抽象」？举一个例子。</summary>

意思是：你不用的特性不付费，你用的特性不比自己手写更贵。比如 `std::vector` 的
`operator[]` 编译后就是一次指针加法，和裸数组一样；`std::sort` 通过模板内联比较器，
和手写快排同样快。代价是编译时间、代码体积和更复杂的语言规则。
</details>

<details>
<summary>4. 编译错误 vs 链接错误，各举一个典型例子。</summary>

编译错误：`int x = "hello";`（类型不兼容）、模板参数推导失败。
链接错误：声明了 `void foo();` 并在 `main` 里调用，但没有提供定义；
或者两个 `.cpp` 都定义了同一个非 `inline` 函数。
</details>

## 延伸

- [cppreference: Translation units](https://en.cppreference.com/w/cpp/language/translation_phases)
- [cppreference: One Definition Rule](https://en.cppreference.com/w/cpp/language/definition)
- 配套实验：[lab01 · 类型、结构体与值语义](../labs/lab01-types-and-structs)
