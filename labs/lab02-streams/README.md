# Lab 02 · Streams 与文本解析

> 对应讲次：[04 Streams](../../notes/04-streams.md)
> 课内对应：Day 4「Six focused exercises covering the core C++ stream topics」

## 目标

写一个**健壮**的日志解析器 + 词频统计器，把 stream 的状态机用对：

- `std::getline` 与 `operator>>` 的区别；
- `failbit / eofbit / badbit` 分别在什么时候被置位；
- 为什么 `while (!in.eof())` 是错的；
- CRLF（`\r\n`）输入如何污染你的字符串比较。

## 规格

接口见 [`include/streams_lab.hpp`](include/streams_lab.hpp)。

### `trim(string_view) -> string`

去掉首尾空白。**必须把 `\r` 也当作空白**，否则从 Windows 文件读进来的每一行结尾都会多一个 `\r`。

### `split(string_view, char) -> vector<string>`

按分隔符切分，保留空字段：

| 输入 | 输出 |
|------|------|
| `"a,b,c"` | `{"a","b","c"}` |
| `"a,,b"` | `{"a","","b"}` |
| `""` | `{""}` |

### `tokenize(string_view) -> vector<string>`

按**非字母数字**切分并转小写：`"Hello, world!"` → `{"hello","world"}`。

### `parse_log(istream&) -> vector<LogEntry>`

- 每行格式：`<LEVEL> <message>`，LEVEL 是第一个空白前的字段；
- 空行与 `#` 开头的注释行**跳过，但仍占据行号**；
- `line` 是 1-based 物理行号；
- 只有 LEVEL 没有消息时，`message` 为空串；
- 不修改调用方 stream 的后续可用性（读完 `clear()` 状态位）。

### `count_levels(entries) -> map<string,int>`

### `count_words(istream&) -> map<string,int>`

对整条流做 token 统计。`map` 保证遍历时 key 有序——这正好让你不必再排序就能打印。

## 实现提示

```cpp
std::string line;
while (std::getline(input, line)) {   // 正确：读失败/EOF 都会让条件为 false
  ...
}

// 错误示范：
// while (!input.eof()) { std::getline(input, line); ... }
// 最后一次 getline 失败后 eof 才被置位，循环体多用了一轮「空行」。
```

- `getline` 会**吃掉**分隔符但不会吃掉 `\r`，所以要先 `trim` 再判断 `empty()`。
- 统计用 `++counts[key]`：`map::operator[]` 对不存在的 key 会值初始化成 0，一行搞定。
- 别把 `std::cin` 传进 `count_words` 后又在别处继续读——读完要 `clear()`，并把已消费的内容考虑进去。

## 构建与运行

```bash
cmake -S . -B build && cmake --build build -j
./build/labs/lab02-streams/lab02_demo
./build/labs/lab02-streams/lab02_demo labs/lab02-streams/data/sample.log
ctest --test-dir build -R lab02 --output-on-failure
```

`lab02_demo` 不带参数时使用内置样例（其中一行故意写成 CRLF），可以直观看到解析结果。

## 验收标准

- `ctest -R lab02` 全绿；
- `parse_log` 对含注释、空行、CRLF 的输入返回正确的行号与字段；
- `tokenize("Hello, world! 42")` → `{"hello","world","42"}`；
- 即使最后一行没有换行符也能被读到。

## 思考题

<details>
<summary>1. <code>std::getline</code> 读到文件末尾时，<code>eofbit</code> 和 <code>failbit</code> 谁先被置位？</summary>

`getline` 一直读到分隔符或 EOF。如果读到了字符但没读到分隔符，它会把这些字符交给调用方，
同时置 `eofbit`；如果连一个字符都没读到（文件正好在末尾），则置 `failbit`。
两种情况流都会转成 `false`，所以 `while (std::getline(...))` 两种都能正确处理。
</details>

<details>
<summary>2. 为什么 <code>count_words</code> 里没有对 <code>input</code> 做 <code>clear()</code> 也能工作，但我还是加了？</summary>

`getline` 读到 EOF 会置 `eofbit`（可能还有 `failbit`）。函数返回后调用方如果还想复用这条流，
不 `clear()` 的话后续读取会立刻失败。这是「函数不应留下副作用」的体现。
</details>

<details>
<summary>3. <code>operator&gt;&gt;</code> 读 <code>int</code> 时遇到 <code>"12abc"</code> 会怎样？</summary>

它会读入 `12`，把 `abc` 留在缓冲区，并**不**置 failbit。只有当一个字符都读不进去时
（比如输入是 `"abc"`）才置 `failbit` 且目标变量保持原值（C++11 起会被置 0）。
所以「用 `>>` 逐字段解析」必须额外校验剩余内容。
</details>
