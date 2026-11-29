# 04 · Streams

> 2026 Fall 第 4 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-04-Streams.pdf)
> 一句话：流是「字符序列 + 缓冲区 + 状态机」，用错状态机是 I/O bug 的主要来源。

## 这一讲想解决什么问题

`std::cin >> x` 和 `std::getline(std::cin, s)` 看起来都是「读输入」，行为却完全不同：
一个跳过空白、按类型解析，一个读到换行为止、原样保留。混用它们会出现「跳过了第一行」的怪事。
这一讲把流拆成三层，让你能预判每一次读取的结果。

## 流的分层

```text
ios_base        格式化标志、精度、进制、locale
  └── basic_ios<char>      状态位、缓冲区指针、tie
        ├── basic_istream   >>、get、getline、read、seekg
        └── basic_ostream   <<、put、write、flush、seekp
              └── basic_iostream（fstream / stringstream 同时具备读写）
```

- **streambuf** 才是真正搬字节的地方；`istream` / `ostream` 负责格式化。
- 每个流对象持有一个缓冲区；`cout` 通常行缓冲/全缓冲，`cerr` 无缓冲。
- 流不可拷贝（拷贝构造被删除），只能按引用传递——这也是为什么 `operator<<` 必须返回 `ostream&`。

```cpp
std::ostream& operator<<(std::ostream& os, const Point& p) {
  return os << '(' << p.x << ", " << p.y << ')';   // 返回引用以支持链式调用
}
```

## 状态位

| 位 | 含义 | 典型触发 |
|----|------|----------|
| `goodbit` | 一切正常 | 初始状态 |
| `eofbit` | 到达输入末尾 | `getline` 读到最后一个字符之后 |
| `failbit` | 格式化失败 / 类型不匹配 | `cin >> int` 遇到 `"abc"` |
| `badbit` | 底层 I/O 错误（不可恢复） | 磁盘故障、缓冲区损坏 |

```cpp
int x;
if (std::cin >> x) {
  // 成功
} else if (std::cin.eof()) {
  // 输入结束
} else if (std::cin.fail()) {
  // 类型不匹配，流已不可用，需要 clear() 才能继续读
  std::cin.clear();
  std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');  // 丢掉坏行
}
```

**流对象可以直接当条件用**：`if (stream)` 等价于 `!stream.fail()`（`badbit` 也包含在内），
所以 `while (std::getline(in, line))` 是最常见的读循环写法。

`failbit` 置位后所有后续读取都会立刻失败，必须 `clear()`。这是「读一次失败，整个循环空转」
的根源：

```cpp
// 错误示范
while (!std::cin.eof()) {
  int x;
  std::cin >> x;      // 一旦 fail，x 不变，eof 也没置位 -> 死循环
  use(x);
}
```

## 格式化输入 `>>`

```cpp
int a;  double b;  std::string word;
std::cin >> a >> b >> word;
```

`>>` 的行为：

1. 跳过前导空白（除非设置了 `std::noskipws`）；
2. 按目标类型解析，尽可能多地消费能构成合法值的字符；
3. 遇到不匹配的字符**停止**，把它留在缓冲区；若一个字符都没读到，置 `failbit`；
4. C++11 起，读取失败时数值目标被置为 `0`（C++11 之前保持不变）。

```cpp
std::istringstream in("12abc");
int x = 0;
in >> x;              // x == 12，'a' 留在缓冲区，流仍然 good
std::string rest;
in >> rest;           // rest == "abc"
```

这个「部分成功」的行为经常被忽略：`"12abc"` 不是错误，只是「读到了 12，后面还有东西」。

## 非格式化输入

```cpp
std::string line;
std::getline(std::cin, line);      // 读到 '\n'，丢弃 '\n'，不保留 '\r'
char ch;
std::cin.get(ch);                  // 读一个字符，包括空白和 '\n'
std::cin.get();                    // 读一个字符并返回 int（EOF 时为 -1）
std::cin.read(buffer, n);          // 读 n 个字节，不追加 '\0'
std::cin.ignore(n, delim);         // 丢弃最多 n 个字符，直到 delim
std::cin.peek();                   // 看下一个字符，不消费
std::cin.unget(); / putback(ch);   // 回退一个字符
```

### `>>` 与 `getline` 混用

```cpp
int age;
std::string name;
std::cin >> age;            // 读 "18"，'\n' 留在缓冲区
std::getline(std::cin, name);  // 立刻读到空行！name == ""
```

修复方式：在读之前丢弃行尾

```cpp
std::cin >> age;
std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
std::getline(std::cin, name);
```

### CRLF

`getline` 只把 `'\n'` 当分隔符，`'\r'` 会留在行尾。从 Windows 文件读入的每一行都带 `\r`，
导致 `line == "hello"` 为 false、`line.size()` 比预期大 1、`stoi` 末尾报错。处理方式：
读完统一 `trim`（见 [lab02](../labs/lab02-streams)）。

## `stringstream`：内存里的流

```cpp
// 解析：把一行拆成字段
std::istringstream row("42,alice,3.5");
std::string token;
while (std::getline(row, token, ',')) { use(token); }

// 格式化：拼字符串（比 + 拼接更清晰）
std::ostringstream out;
out << "id=" << 42 << " score=" << std::fixed << std::setprecision(2) << 3.14159;
std::string text = out.str();

// 类型转换（C++17 之后有 from_chars/to_chars，性能更好）
int value;
std::istringstream("123") >> value;
```

`stringstream` 的常见坑：**重复使用时要 `clear()` + `str("")`**，否则状态位和内容都还在。

```cpp
std::stringstream ss;
ss << 1;
int a; ss >> a;      // 读到 1，但随后 eofbit 置位
ss.clear();          // 清状态
ss.str("");          // 清内容
ss << 2;
```

## 文件流

```cpp
#include <fstream>

std::ifstream in("data.txt");                 // 默认 ios::in
if (!in) throw std::runtime_error("cannot open data.txt");

std::ofstream out("out.txt", std::ios::out | std::ios::trunc);
out << "hello\n";

std::fstream io("both.txt", std::ios::in | std::ios::out);
```

| 模式 | 含义 |
|------|------|
| `ios::in` | 读 |
| `ios::out` | 写（默认截断） |
| `ios::app` | 追加，总是写到末尾 |
| `ios::trunc` | 打开时清空 |
| `ios::ate` | 打开后定位到末尾（但可写任意位置） |
| `ios::binary` | 二进制模式（Windows 上不做 CRLF 转换） |

文件流是 RAII 的：离开作用域自动关闭文件。但**关闭失败无法从析构函数里报告**，
需要检查时显式 `close()` 并检查状态：

```cpp
out.close();
if (!out) { /* 写入失败（磁盘满等） */ }
```

### 定位

```cpp
in.seekg(0, std::ios::end);
const auto size = in.tellg();       // 文件大小
in.seekg(0, std::ios::beg);

out.seekp(0, std::ios::beg);        // 覆盖写
```

文本模式下 `tellg()` 返回的位置不一定是字节偏移，`seekg` 也只应使用之前 `tellg` 得到的值。
要精确按字节操作就用 `std::ios::binary`。

## 输出格式控制

```cpp
#include <iomanip>

std::cout << std::fixed << std::setprecision(2) << 3.14159 << '\n';  // 3.14
std::cout << std::setw(8) << std::setfill('0') << 42 << '\n';        // 00000042
std::cout << std::hex << 255 << '\n';                                // ff
std::cout << std::boolalpha << true << '\n';                         // true

std::cout << std::defaultfloat << std::setprecision(6);              // 恢复
```

`setw` 只影响**下一次**输出；`fixed`、`hex`、`setfill` 会一直生效，记得恢复。

## 自定义类型的 `>>` / `<<`

```cpp
struct Point { double x, y; };

std::istream& operator>>(std::istream& is, Point& p) {
  // 先读进临时变量：失败时不要污染 p
  double x = 0, y = 0;
  if (is >> x >> y) p = Point{x, y};
  return is;   // 失败时流状态已由 >> 设置，调用方负责检查
}

std::ostream& operator<<(std::ostream& os, const Point& p) {
  return os << p.x << ' ' << p.y;
}
```

要点：返回引用、失败时不要修改目标对象、让流自己携带错误状态（不要在里面抛异常）。

## 性能

```cpp
std::ios::sync_with_stdio(false);   // 关闭与 C stdio 的同步，大幅加速
std::cin.tie(nullptr);              // 解除 cin/cout 绑定，避免每次读之前 flush cout
```

- `std::endl` 每次都 flush；循环里用 `'\n'`。
- 大量格式化输出考虑 `std::format`（C++20）或 `to_chars`。
- 读大文件时一次性读入内存（`istreambuf_iterator`）常常比逐行快，但要注意内存。

## 陷阱

- 忘记检查 `ifstream` 是否成功打开，之后所有读取都静默失败。
- `while (!eof())` 是错的：`eofbit` 在**读失败之后**才置位，循环体多跑一轮。
- `getline` 与 `>>` 混用不清理换行，导致「空行」。
- `ss.str("")` 不清状态位，`ss.clear()` 不清内容——两个都要。
- 文本模式下 `tellg()` 不是字节数（Windows 会把 `\r\n` 当一个字符）。

## 自测题

<details>
<summary>1. 为什么 <code>while (!in.eof()) { getline(in, line); use(line); }</code> 会多处理一次？</summary>

`getline` 读到文件末尾时，先成功返回最后一行（并置 `eofbit`），下一轮条件 `!eof()` 为 false，
所以 `getline` 版本不会多跑。真正多跑一轮的是 `while (!in.eof()) { in >> x; use(x); }`：
输入耗尽时 `>>` 失败、置 `failbit`，但**循环体已经执行完了**——`use` 拿到的是上一次的值
（或 C++11 起的 0），然后条件才看到 `eof` 并退出。
标准写法把读取放进条件：`while (in >> x) use(x);`。
</details>

<details>
<summary>2. <code>std::cin &gt;&gt; x</code> 失败后，<code>x</code> 的值是什么？</summary>

C++11 起，如果解析失败，`x` 被置为 0（值初始化）。C++11 之前保持不变。
无论哪种，流都会置 `failbit`，后续读取全部失败，必须 `clear()`。
</details>

<details>
<summary>3. 什么时候必须用二进制模式？</summary>
 
读写的不是文本（图片、序列化数据），或者需要精确的字节偏移（`tellg`/`seekg`），
或者不想让 Windows 把 `\n` 转成 `\r\n`。文本模式下这两个转换会改变字节数。
</details>

<details>
<summary>4. 为什么 <code>operator&lt;&lt;</code> 要返回 <code>std::ostream&amp;</code>？</summary>

为了支持链式调用 `os << a << b`，以及让调用方能检查最终状态（`if (os) ...`）。
返回 `void` 会让链式表达式失效，返回副本则无法拷贝流（流不可拷贝）。
</details>

<details>
<summary>5. <code>std::endl</code> 为什么慢？</summary>

它等价于 `os.put('\n'); os.flush();`。flush 会触发系统调用（或至少把缓冲区推到设备），
在循环里每次输出都 flush 会损失几个数量级的吞吐。用 `'\n'`，需要时再手动 `flush()`。
</details>

## 延伸

- [cppreference: std::basic_istream](https://en.cppreference.com/w/cpp/io/basic_istream)
- [cppreference: std::getline](https://en.cppreference.com/w/cpp/string/basic_string/getline)
- 配套实验：[lab02 · Streams 与文本解析](../labs/lab02-streams)
