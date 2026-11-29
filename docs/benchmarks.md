# 微基准：本仓库的性能主张都可以复现

> 本文件由 `python scripts/bench.py` **自动生成**，请勿手改。
> 最近一次运行：2026-11-29 23:19 ｜ 机器：Windows 11 / AMD64 / AMD64 Family 25 Model 97 Stepping 2, AuthenticAMD
> 工具链：GCC 13.2.0 | C++20 | 64-bit | 16 hw threads | NDEBUG

这里的数字只回答一个问题：**两个实现谁更快、大致快多少**。
它们不是对你机器的性能承诺——换 CPU、换标准库实现，绝对值都会变，但数量级的差距通常稳定。

## 复现方式

```bash
python scripts/bench.py          # 配置 + 构建 + 运行 + 重新生成本文件
python scripts/bench.py --quick  # 跳过最慢的几组
```

底层就是 `bench/bench_main.cpp` 这个 target，可以直接跑：

```bash
cmake -S . -B build-bench -DCMAKE_BUILD_TYPE=Release && cmake --build build-bench
./build-bench/bench/cs106l_bench            # 人类可读表格
./build-bench/bench/cs106l_bench --csv      # 供脚本解析
```

## 读数

| 对比 | 倍数 | 单位 | 原因 |
|------|------|------|------|
| 遍历：list / vector | **25.8×** | ns/elem | 连续内存的缓存局部性 |
| 头部插入：vector / deque | **774.6×** | ns/insert | vector 头部插入要搬移全部元素 |
| 头部插入：list / deque | **49.3×** | ns/insert | list 每插一个节点就分配一次 |
| 查找：map / unordered_map | **33.3×** | ns/lookup | 树高 log n vs 哈希均摊 O(1) |
| 扩容：不 reserve / reserve | **1.7×** | ns/elem | 重复分配 + 搬移旧元素 |
| 扩容：移动构造不 noexcept / noexcept | **2.2×** | ns/elem | move_if_noexcept 退化为拷贝 |
| string 拷贝：长度 16 / 15 | **10.8×** | ns/string | SSO 边界：一旦超过就堆分配 |
| 排序比较器：函数指针 / lambda | **1.4×** | ms/sort | 间接调用无法内联 |

### 编译期就能确定的事实

| 项 | 值 |
|----|----|
| `sizeof(std::string)` | 32.0 B |
| `sizeof(std::optional<int>)` | 8.00 B |
| `sizeof(std::unique_ptr<int>)` | 8.00 B |
| `sizeof(std::shared_ptr<int>)` | 16.0 B |
| `sizeof(std::vector<int>)` | 24.0 B |
| `sizeof(std::map<int,int>)` | 48.0 B |
| `libstdc++ SSO capacity (chars)` | 15.0 chars |

## 全部数据

| suite | case | value | unit |
|-------|------|-------|------|
| sequence | traverse vector (2M int) | 0.27 | ns/elem |
| sequence | traverse deque (2M int) | 0.42 | ns/elem |
| sequence | traverse list (2M int) | 6.85 | ns/elem |
| front-insert | 20k inserts at front: vector | 569 | ns/insert |
| front-insert | 20k inserts at front: deque | 0.73 | ns/insert |
| front-insert | 20k inserts at front: list | 36.2 | ns/insert |
| lookup | 2M hits in map (200k keys) | 150 | ns/lookup |
| lookup | 2M hits in unordered_map (200k keys) | 4.52 | ns/lookup |
| growth | 1M push_back without reserve | 1.68 | ns/elem |
| growth | 1M push_back with reserve | 0.97 | ns/elem |
| noexcept-move | vector<NoexceptMove> growth (no copies) | 157 | ns/elem |
| noexcept-move | vector<ThrowingMove> growth (copies on reallocation) | 337 | ns/elem |
| string | copy 20k strings of length 7 | 2.04 | ns/string |
| string | copy 20k strings of length 15 | 2.71 | ns/string |
| string | copy 20k strings of length 16 | 29.3 | ns/string |
| string | copy 20k strings of length 64 | 39.3 | ns/string |
| string | copy 20k strings of length 1024 | 260 | ns/string |
| sort | sort 200k int with std::less | 7.89 | ms/sort |
| sort | sort 200k int with lambda | 7.93 | ms/sort |
| sort | sort 200k int with function pointer | 11.3 | ms/sort |
| facts | sizeof(std::string) | 32.0 | B |
| facts | sizeof(std::optional<int>) | 8.00 | B |
| facts | sizeof(std::unique_ptr<int>) | 8.00 | B |
| facts | sizeof(std::shared_ptr<int>) | 16.0 | B |
| facts | sizeof(std::vector<int>) | 24.0 | B |
| facts | sizeof(std::map<int,int>) | 48.0 | B |
| facts | libstdc++ SSO capacity (chars) | 15.0 | chars |

## 方法论：为什么这些数字可信

1. **取 5 次运行的最小值。** 噪声是单边的（别的进程只会让程序更慢），最小值是最接近「真实成本」的估计量；平均值会被偶发调度拉高。
2. **计时区外构造输入。** 例如排序基准先把随机数组拷进 buffer，再开始计时，测的是比较器而不是 memcpy。
3. **结果不会被优化掉。** 每个循环的结果都经过 `asm volatile("" : : "r,m"(v) : "memory")` 屏障，编译器无法证明它无用。
4. **固定随机种子。** 查找与排序使用固定种子，任何人重跑得到同一组输入。
5. **强制 `-O2`。** 基准 target 自己加 `-O2`，即使你用 Debug 配置构建，也不会得到慢 10 倍的假数据。
6. **只比较、不排名。** 没有和别的库/语言横向对比，避免「用我的长处打你的短处」。
