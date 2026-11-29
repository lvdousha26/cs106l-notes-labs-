# 16 · RAII, Smart Pointers & Building C++ Projects

> 2026 Fall 第 16 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-16-RAIISmartPointers.pdf)
> 一句话：析构函数是唯一「无论怎么离开作用域都会执行」的代码，用它来释放资源。

## 这一讲想解决什么问题

```cpp
void f() {
  auto* p = new Widget();
  if (bad()) return;        // 泄漏
  if (worse()) throw ...;   // 泄漏
  delete p;
}
```

手动 `delete` 的问题是：**每一条退出路径都要记得释放**，而且异常路径你根本写不全。
RAII 的解法是把「释放」放进析构函数，让编译器保证它在所有路径上执行。
智能指针就是 RAII 用于堆内存的标准实现。

## RAII 的三要素

1. **构造函数获取资源**（打开文件、分配内存、加锁）；构造失败就抛异常，对象不存在；
2. **析构函数释放资源**（关闭文件、`delete`、解锁），且不抛异常；
3. **对象在栈上**（或作为成员），生命周期由作用域决定。

```cpp
{
  std::ofstream out("log.txt");   // 构造：打开文件
  out << "hello\n";
}                                  // 析构：关闭文件（无论是否中途 return/throw）
```

![RAII：三条退出路径汇聚到同一个析构函数](../docs/diagrams/raii-timeline.svg)

### 为什么析构一定执行

- 正常离开作用域：执行；
- `return`：执行；
- 异常抛出、栈展开：执行；
- `std::exit`：**不执行**（这是唯一的主要例外，`exit` 不展开栈）；
- `std::abort` / 段错误：不执行（进程直接死）。

所以 RAII 覆盖了「正常路径 + 异常路径」，但不覆盖「进程被杀」。

## 手写一个 RAII 包装

```cpp
class TempFile {
 public:
  TempFile(std::string path, std::string contents) : path_(std::move(path)) {
    std::ofstream out(path_, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("cannot create " + path_);
    out.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  }

  ~TempFile() {
    std::error_code ec;                       // 析构不能抛异常
    std::filesystem::remove(path_, ec);
  }

  TempFile(const TempFile&) = delete;          // 资源不可共享
  TempFile& operator=(const TempFile&) = delete;
  TempFile(TempFile&& other) noexcept : path_(std::move(other.path_)) {
    other.path_.clear();                       // 源对象不再拥有资源
  }

 private:
  std::string path_;
};
```

三件事：析构释放、禁止拷贝、允许移动（并让源对象「放手」）。

### 作用域守卫

有时你不想为一次性清理写一个类：

```cpp
struct ScopeExit {
  std::function<void()> fn;
  ~ScopeExit() { if (fn) fn(); }
};

void f() {
  ScopeExit guard{[] { std::cout << "cleanup\n"; }};
  // ...
}   // 离开作用域时打印 cleanup
```

截至 C++23，标准库**还没有** `scope_exit`；Library Fundamentals TS v3 提供了
`std::experimental::scope_exit`（头文件 `<experimental/scope>`，GCC/Clang 的 libstdc++/libc++
都能用）。原理完全相同：把清理动作放进一个栈对象的析构里。

## `unique_ptr`：独占所有权

```cpp
#include <memory>

auto p = std::make_unique<Widget>(42);   // 推荐：异常安全、一次分配
// std::unique_ptr<Widget> p(new Widget(42));   // 不推荐：new 和构造之间可能抛异常

p->method();
Widget& ref = *p;
Widget* raw = p.get();                   // 只观察，不转移
Widget* released = p.release();          // 放弃所有权，必须手动 delete
p.reset();                               // 销毁当前对象
auto q = std::move(p);                   // 转移所有权，p 变为空
```

- 大小与裸指针相同（无额外开销）；
- 不可拷贝，只能移动；
- 默认使用 `delete`，可以指定自定义删除器：

```cpp
struct FileCloser {
  void operator()(std::FILE* f) const { if (f) std::fclose(f); }
};
std::unique_ptr<std::FILE, FileCloser> file(std::fopen("data.txt", "r"));
```

`unique_ptr<T[]>` 会对数组用 `delete[]`：

```cpp
auto buffer = std::make_unique<int[]>(1024);
buffer[0] = 1;
```

### 作为成员：pimpl

```cpp
// widget.hpp
class Widget {
 public:
  Widget();
  ~Widget();
  Widget(Widget&&) noexcept;
  Widget& operator=(Widget&&) noexcept;
 private:
  class Impl;
  std::unique_ptr<Impl> impl_;    // 头文件不需要看到 Impl 的定义
};
```

好处：实现细节完全隐藏，修改 `Impl` 不需要重新编译包含 `widget.hpp` 的代码。
代价：一次堆分配、一次间接访问，且析构/移动必须在 `.cpp` 里定义（那里 `Impl` 才是完整类型）。

## `shared_ptr`：共享所有权

```cpp
auto a = std::make_shared<Widget>();
{
  auto b = a;                 // 引用计数 2
  std::cout << a.use_count(); // 2
}                             // b 析构，计数 1
// a 析构，计数 0，Widget 被销毁
```

控制块里存：强引用计数、弱引用计数、删除器、分配器。`make_shared` 把对象和控制块
分配在同一块内存里，一次分配、缓存友好。

```cpp
// 自定义删除器：注意 deleter 是控制块的一部分，不是 shared_ptr 的类型参数
std::shared_ptr<std::FILE> f(std::fopen("x", "r"), [](std::FILE* p) { if (p) std::fclose(p); });
```

### 循环引用与 `weak_ptr`

```cpp
struct Node {
  std::shared_ptr<Node> next;
  std::weak_ptr<Node> prev;     // 打断循环
};
```

两个 `shared_ptr` 互相指向 → 计数永远不为 0 → 泄漏。把其中一条边改成 `weak_ptr`：
它不增加强引用计数，使用时 `lock()` 提升：

```cpp
if (auto locked = node->prev.lock()) locked->value;
else { /* 对象已销毁 */ }
```

`weak_ptr` 的典型用途：缓存、观察者列表、父子关系中的「子指向父」、打破环。

### `enable_shared_from_this`

```cpp
class Session : public std::enable_shared_from_this<Session> {
 public:
  void start() {
    auto self = shared_from_this();   // 获得指向自己的 shared_ptr
    async_op([self] { self->handle(); });
  }
};
```

前提：对象必须已经由 `shared_ptr` 管理。在构造函数里调用 `shared_from_this()` 会抛
`bad_weak_ptr`（控制块还没建立）。

## 所有权设计原则

| 场景 | 参数/返回 |
|------|-----------|
| 只读、不涉及所有权 | `const T&` |
| 需要修改调用方对象 | `T&` |
| 可能为空、不涉及所有权 | `T*` |
| 转移所有权 | `std::unique_ptr<T>`（按值） |
| 共享所有权 | `std::shared_ptr<T>`（按值，或 `const&` 避免计数增减） |
| 只观察 `shared_ptr` 管理的对象 | `T*` / `T&` / `weak_ptr<T>` |

**不要**在函数参数里写 `shared_ptr<T>` 来表达「我要用这个对象」——除非你确实要延长生命周期。
每次按值传递都会改变原子引用计数，是实打实的开销。

```cpp
void bad(std::shared_ptr<Widget> w);              // 计数 ++/--，多数时候没必要
void good(const Widget& w);                        // 调用方保证对象存活
void good2(Widget* w);                             // 可能为空，不涉及所有权
```

## 用 CMake 组织一个 C++ 项目

```text
cs106l-notes-labs/
├── CMakeLists.txt
├── common/              # 可复用的测试框架（静态库）
├── labs/
│   └── lab02-streams/
│       ├── CMakeLists.txt
│       ├── include/     # 对外头文件
│       ├── src/         # 实现
│       ├── tests/       # 测试
│       └── main.cpp     # demo
└── build/               # 构建产物（不进版本库）
```

```cmake
cmake_minimum_required(VERSION 3.16)
project(cs106l_notes_labs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(lab02_core STATIC src/streams_lab.cpp)
target_include_directories(lab02_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lab02_core PUBLIC warnings)

add_executable(lab02_demo main.cpp)
target_link_libraries(lab02_demo PRIVATE lab02_core)

enable_testing()
add_executable(lab02_tests tests/test_streams.cpp)
target_link_libraries(lab02_tests PRIVATE lab02_core testfw)
add_test(NAME lab02 COMMAND lab02_tests)
```

### `PUBLIC` / `PRIVATE` / `INTERFACE`

- `PRIVATE`：只有本 target 用；
- `PUBLIC`：本 target 用，且**传递给依赖它的 target**；
- `INTERFACE`：本 target 不用，只传递给依赖者（header-only 库常用）。

`target_include_directories(lab02_core PUBLIC include)` 意味着链接 `lab02_core` 的
可执行文件自动获得 `include` 搜索路径——这是 CMake 的「用法要求」（usage requirements）。

### 构建与测试

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
```

| 构建类型 | 含义 |
|----------|------|
| `Debug` | `-g -O0`，断言开启 |
| `Release` | `-O2/-O3 -DNDEBUG` |
| `RelWithDebInfo` | 优化 + 调试符号（性能分析用） |
| `MinSizeRel` | 优化体积 |

### 静态库 vs 动态库

```cmake
add_library(mylib STATIC src/a.cpp)    # .a / .lib，链接进可执行文件
add_library(mylib SHARED src/a.cpp)    # .so / .dll，运行期加载
```

静态库部署简单（单文件），但体积大、更新要重新链接；动态库可共享、可热更新，
但需要处理运行时搜索路径（`rpath` / `PATH`）。

### 依赖管理

| 方式 | 适用 |
|------|------|
| `FetchContent` | 从源码拉取并一起构建 |
| `vcpkg` / `conan` | 包管理器，预编译二进制 |
| `find_package` | 使用系统已安装的库 |

```cmake
include(FetchContent)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.14.0)
FetchContent_MakeAvailable(googletest)
```

## 陷阱

- `shared_ptr` 循环引用 → 泄漏。用 `weak_ptr` 打断。
- `std::shared_ptr<T>(new T)` 两次分配，且 `f(shared_ptr<T>(new T), g())` 中 `g()` 抛异常会泄漏；
  用 `make_shared`。
- 用 `get()` 拿到的裸指针在 `shared_ptr` 销毁后继续使用 → 悬垂。
- 析构函数抛异常 → 栈展开时 `std::terminate`。清理用不抛的接口（`error_code` 版本）。
- `unique_ptr` 的删除器是类型的一部分（`unique_ptr<T, D>`），`shared_ptr` 的不是——
  所以 `shared_ptr` 可以跨不同删除器的接口传递。
- 在构造函数里调用 `shared_from_this()` → `bad_weak_ptr`。
- 用 `std::exit` 退出 → 栈不展开，RAII 不执行。

## 自测题

<details>
<summary>1. 为什么 <code>make_shared</code> 比 <code>shared_ptr(new T)</code> 好？</summary>

两点：(a) 一次分配而不是两次（对象 + 控制块合并），更快、缓存更友好；
(b) 避免 `f(std::shared_ptr<T>(new T), g())` 中参数求值顺序导致的泄漏——`g()` 先执行并抛异常时，
`new T` 已经分配但还没有交给 `shared_ptr`。
</details>

<details>
<summary>2. <code>unique_ptr</code> 的大小是多少？为什么？</summary>

默认删除器下和裸指针一样大（8 字节）。删除器是类型的一部分，无状态的删除器（如 `default_delete`）
经过空基类优化后不占空间。而 `shared_ptr` 通常是裸指针的两倍（对象指针 + 控制块指针）。
</details>

<details>
<summary>3. 什么时候用 <code>weak_ptr</code>？</summary>

需要「观察但不拥有」由 `shared_ptr` 管理的对象时。典型场景：缓存（不想让缓存延长对象寿命）、
观察者列表（被观察者不该持有观察者）、父子关系中子指向父（避免环）。
使用前必须 `lock()`，因为对象可能已经被销毁。
</details>

<details>
<summary>4. RAII 能保证 <code>std::exit</code> 时释放资源吗？</summary>

不能。`std::exit` 不会展开栈，栈上的对象析构函数不会执行（全局/静态对象的析构会执行）。
同理 `std::abort`、段错误、`kill -9` 都不会。RAII 保证的是「正常控制流 + 异常」下的清理。
</details>

<details>
<summary>5. CMake 里 <code>PUBLIC</code> 和 <code>PRIVATE</code> 的 include 路径有什么区别？</summary>

`PUBLIC` 的 include 目录会传递给所有链接本 target 的目标；`PRIVATE` 只用于编译本 target。
头文件目录通常用 `PUBLIC`（因为使用者的源文件要 `#include` 你的头），实现细节用 `PRIVATE`。
</details>

## 延伸

- [cppreference: RAII](https://en.cppreference.com/w/cpp/language/raii)
- [cppreference: std::unique_ptr](https://en.cppreference.com/w/cpp/memory/unique_ptr)
- [cppreference: std::shared_ptr](https://en.cppreference.com/w/cpp/memory/shared_ptr)
- [CMake 官方教程](https://cmake.org/cmake/help/latest/guide/tutorial/index.html)
- 配套实验：[lab09 · RAII 与智能指针](../labs/lab09-optional-raii-smart-pointers)
