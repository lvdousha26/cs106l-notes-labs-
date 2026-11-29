# Lab 03 · 容器选型：从 `vector` 到 `set` 索引

> 对应讲次：[05 Containers](../../notes/05-containers.md)
> 课内对应：Day 5「Lap times, team sponsors, and the containers that hold them」

## 目标

同一份「圈速数据」，用四种容器各承担它最擅长的事：

| 需求 | 容器 | 复杂度 |
|------|------|--------|
| 顺序追加记录 | `std::vector<Lap>` | 尾插摊还 O(1) |
| 按车手聚合 | `std::map<string, DriverStats>` | O(log n) 查找/插入 |
| 维护实时排行榜 | `std::set<pair<int,string>>` | 插入 O(log n)，遍历即有序 |
| 「有没有这个人」 | `std::set<string>` / `unordered_set` | O(log n) / 均摊 O(1) |

> **实测**：本机数据里，遍历 200 万元素 `list` 比 `vector` 慢约 26×，2 万次头部插入
> `vector` 比 `deque` 慢约 780×。数字与脚本见 [`docs/benchmarks.md`](../../docs/benchmarks.md)。

## 规格

接口见 [`include/race_stats.hpp`](include/race_stats.hpp)。

### `parse_laps(istream&) -> vector<Lap>`

- 每行 `<driver> <lap_ms>`；空行与 `#` 注释跳过；
- 缺少字段、时间不是整数、时间 ≤ 0、行尾有多余内容 → 抛 `std::invalid_argument`，
  消息里带 1-based 行号；
- 读完 `clear()` 流状态。

> 这里用异常而不是 `optional`：输入文件格式错误是**部署期**故障，不是用户输入的日常分支，
> 让程序带着行号直接失败比返回一个「部分成功」的 vector 更容易排查。

### `summarize(laps) -> map<string, DriverStats>`

累加 `laps / total_ms / best_ms`，`best_ms` 初始为 0 表示「还没有圈速」。

### `ranking(stats, limit) -> vector<string>`

按 `total_ms` 升序，时间相同按名字升序；最多返回 `limit` 个。

### `drivers_under(stats, threshold_ms) -> vector<string>`

`total_ms < threshold_ms`（严格小于），按名字升序。

## 实现提示

- 聚合时用 `stats[lap.driver]`：`map::operator[]` 对缺失 key 做值初始化，
  省掉 `if (auto it = stats.find(...); it != end)` 的样板代码。
- 排行榜用 `std::set<std::pair<int, std::string>>`：`pair` 的字典序比较正好是
  「先比时间、再比名字」，插入即有序，取前 k 个只要遍历。
- 不要用 `std::sort` 直接排 `map`——它是按 key 有序的，值序需要额外索引或排序后的 vector。
- `reserve()` 只对 `vector` 有意义，`map` 没有。

## 构建与运行

```bash
cmake -S . -B build && cmake --build build -j
./build/labs/lab03-containers/lab03_demo
ctest --test-dir build -R lab03 --output-on-failure
```

预期 demo 输出（节选）：

```text
pos   driver  laps    total     best      avg
1     LEC     1       92100     92100     92100
2     HAM     2       183380    91500     91690
3     VER     3       273733    90999     91244

top 2: LEC HAM
under 275s: HAM LEC VER
```

## 验收标准

- `ctest -R lab03` 全绿；
- 排行榜在总分相同时按名字排序；
- `limit = 0` 返回空，`limit` 超过人数时返回全部；
- 非法输入抛 `std::invalid_argument` 且消息含行号。

## 思考题

<details>
<summary>1. 为什么 <code>ranking</code> 不直接遍历 <code>map</code> 取前 k 个？</summary>

`map` 按 **key**（车手名）有序，而排行榜要按 **value**（总时间）有序。
`std::map` 没有「按值排序」的接口，所以要么建一个值序索引（`set<pair>`），
要么把数据拷进 vector 再 `sort`。前者适合反复查询，后者适合一次性输出。
</details>

<details>
<summary>2. <code>std::map</code> 和 <code>std::unordered_map</code> 在这个实验里怎么选？</summary>

本实验数据量小、需要**确定性输出**（测试要可重复），所以 `map` 更合适：
遍历顺序固定，日志/测试都稳定。`unordered_map` 均摊 O(1) 更快，但遍历顺序依赖哈希，
一旦要输出就必须额外排序，且要自己写 `hash`（对自定义 key）。数据量大、只查不遍历时选它。
</details>

<details>
<summary>3. <code>std::vector&lt;Lap&gt;</code> 在 <code>parse_laps</code> 里不断 <code>push_back</code>，为什么不需要提前知道大小？</summary>

`vector` 容量不足时按几何级数扩容（通常 1.5× 或 2×），把旧元素**移动**到新缓冲区。
n 次尾插的总代价是 O(n)，均摊到每次是 O(1)。代价是扩容瞬间的分配与搬移；
如果事先知道规模，`reserve()` 可以消除这些搬移。
</details>

<details>
<summary>4. 如果把 <code>DriverStats</code> 存成 <code>map<string, DriverStats*></code> 会怎样？</summary>

你需要自己管理每个 `new` 出来的对象：谁负责 `delete`、异常中途抛出时会不会泄漏、
map 拷贝时指针是否要深拷贝。没有任何收益——`DriverStats` 只有三个 int，
按值存储既安全又快（cache 友好）。「用指针避免拷贝」只在对象很大或需要多态时才成立。
</details>
