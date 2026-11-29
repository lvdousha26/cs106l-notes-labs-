# Lab 09 · `std::optional`、RAII 与智能指针

> 对应讲次：[15 `std::optional` & Type Safety](../../notes/15-optional-and-type-safety.md)、[16 RAII, Smart Pointers & Building C++ Projects](../../notes/16-raii-smart-pointers.md)
> 课内对应：Day 13「Practice strong typing, missing values with std::optional」、Day 14「Pack an RAII lunchbox, share fruit with smart pointers」

## 目标

把「资源安全」的三个层次串起来：

1. **类型安全**：`enum class` + `std::optional` 把「可能没有值」写进类型；
2. **RAII**：析构函数是你唯一能保证被执行的代码，用它来释放资源；
3. **所有权**：`unique_ptr` 表达独占，`shared_ptr` 表达共享，裸指针只用来「观察」。

## 规格

接口见 [`include/safety.hpp`](include/safety.hpp)。

### 类型安全

```cpp
enum class LogLevel { Debug, Info, Warning, Error };

std::optional<LogLevel> parse_level(std::string_view text);  // 大小写不敏感，未知 -> nullopt
std::string_view to_string(LogLevel level);

std::optional<int> to_int(std::string_view text);   // 必须整串都是数字，否则 nullopt
std::optional<double> safe_divide(double num, double den);  // den == 0 -> nullopt
int get_or_default(const std::map<std::string,int>&, const std::string& key, int fallback);
```

`to_int("42")` 必须返回 42；`to_int("4x")`、`to_int("")`、`to_int(" 42")` 必须返回 `nullopt`。

### RAII

```cpp
class TempFile {          // 构造时创建文件，析构时删除；不可拷贝，可移动
  explicit TempFile(std::string path, std::string contents);
  ~TempFile();
  const std::string& path() const;
  bool exists() const;
};

class FileHandle {        // Rule of Zero：资源由 std::ifstream 成员管理
  explicit FileHandle(std::string path);  // 打不开 -> std::runtime_error
  std::string read_all();
};
```

### 所有权

```cpp
class Directory {         // 独占所有权树，只能移动、不能拷贝
  Directory& add(std::unique_ptr<Directory> child);
  const Directory* find(std::string_view name) const;  // 返回观察指针，不转移所有权
  std::size_t size() const;                             // 含自身的节点总数
};

std::shared_ptr<Node> make_chain(std::initializer_list<int> values);
std::size_t chain_length(const std::shared_ptr<Node>& head);
```

## 实现提示

- `std::optional<T>` 不是指针：`*opt` 在空值时是 UB，要么先 `has_value()`，要么用 `value_or()`。
  它也不分配堆内存（值内联存储），比 `unique_ptr<T>` 更适合「小对象 + 可能没有」。
- `parse_level` 用 `std::tolower` 时先把 `char` 转 `unsigned char`，否则非 ASCII 字节是 UB。
- `TempFile` 的析构函数不能抛异常：用 `std::error_code` 版本的 `std::filesystem::remove`。
- `FileHandle` 不要手写析构：`std::ifstream` 的析构函数会关闭文件。成员已经 RAII 了，
  你只需要「什么都不做」——这就是 Rule of Zero。
- `Directory` 里存 `std::vector<std::unique_ptr<Directory>>`：容器负责调用每个元素的析构，
  `unique_ptr` 负责 `delete`，你一行 `delete` 都不用写，也不会有泄漏。
- `find` 返回 `const Directory*` 而不是 `Directory*`：观察者不应该改树的结构；
  返回 `unique_ptr&` 会把所有权暴露出去，调用方可以 `std::move` 走，树就被掏空了。
- `shared_ptr` 的引用计数是原子操作，**不要**为了「省一次拷贝」到处传 `shared_ptr`；
  函数参数用 `const shared_ptr<T>&` 或 `T*`/`T&`。

## 构建与运行

```bash
cmake -S . -B build && cmake --build build -j
./build/labs/lab09-optional-raii-smart-pointers/lab09_demo
ctest --test-dir build -R lab09 --output-on-failure
```

建议再跑一次消毒器构建，验证 RAII 确实没有泄漏：

```bash
cmake -S . -B build-asan -DCS106L_SANITIZE=ON && cmake --build build-asan -j
ctest --test-dir build-asan -R lab09 --output-on-failure
```

## 验收标准

- `ctest -R lab09` 全绿；
- `to_int(" 42")` 与 `to_int("4x")` 返回 `nullopt`；
- `TempFile` 离开作用域后 `std::filesystem::exists(path) == false`；
- `Directory` 能 `find` 到孙节点，`size()` 统计整棵树；
- `Directory` 不可拷贝（`static_assert(!std::is_copy_constructible_v<Directory>)`）；
- ASan 构建下零泄漏、零 UB。

## 思考题

<details>
<summary>1. <code>std::optional&lt;T&gt;</code> 和「返回指针 + <code>nullptr</code>」相比好在哪？</summary>

指针版本需要有人拥有那个对象，否则你得 `new` 一个再让调用方 `delete`——把「可能没有值」
变成了「内存管理问题」。`optional` 把值**内联**存在栈上，没有分配、没有所有权问题，
并且类型上就写着「可能为空」，调用方不会忘记检查。
</details>

<details>
<summary>2. 为什么 <code>TempFile</code> 的析构函数必须 <code>noexcept</code>？</summary>

析构函数在栈展开（异常传播）过程中也可能被调用。如果此时它再抛异常，
程序会直接 `std::terminate`。所以析构里的清理必须用不抛的接口（`error_code` 版本），
或者在内部 `try/catch` 吞掉。C++11 起析构函数默认就是 `noexcept` 的，除非你显式声明可能抛。
</details>

<details>
<summary>3. <code>Directory</code> 为什么不能拷贝？</summary>

它持有 `vector<unique_ptr<Directory>>`，`unique_ptr` 不可拷贝，所以拷贝构造被自动删除。
这其实是**好事**：深拷贝一棵树需要递归克隆每个节点，代价高且容易写错；
需要「共享的树」时应该用 `shared_ptr`，而不是偷偷拷贝。
</details>

<details>
<summary>4. <code>shared_ptr</code> 的循环引用会怎样？怎么破？</summary>

两个对象互相持有 `shared_ptr` 时，引用计数永远不会归零，内存泄漏。
用 `std::weak_ptr` 打断其中一条边（通常是「子指向父」的那条），
需要访问时 `lock()` 提升成 `shared_ptr` 并检查是否仍存活。
</details>

<details>
<summary>5. <code>make_shared&lt;T&gt;</code> 比 <code>shared_ptr&lt;T&gt;(new T)</code> 好在哪？</summary>

`make_shared` 把控制块和对象分配在**同一块内存**里：一次分配而不是两次，
缓存局部性更好；并且避免了 `f(shared_ptr<T>(new T), g())` 中 `g()` 抛异常导致 `new T` 泄漏的求值顺序问题。
</details>
