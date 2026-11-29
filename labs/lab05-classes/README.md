# Lab 05 · 类、封装、运算符重载与 static

> 对应讲次：[07 Classes](../../notes/07-classes.md)、[11 Operator Overloading & Static](../../notes/11-operator-overloading-and-static.md)
> 课内对应：Day 7「Run a building's elevators」、Day 11「Rank, team up, and befriend superheroes」

## 目标

同时实现两种抽象，并体会它们的设计差异：

- **值类型 `Money`**：可拷贝、可比较、可运算，没有身份，只有数值；
- **实体 `Account`**：有身份（owner）、有可变状态（balance）、**有不变式**（余额永不为负）。

## 规格

接口见 [`include/bank.hpp`](include/bank.hpp)。

### `Money`

```cpp
explicit Money(long long cents);      // 显式：禁止 `Money m = 500;` 这种单位歧义
static Money from_yuan(long long);    // 以元构造
Money& operator+=(const Money&);      // 复合赋值返回 *this
Money operator-() const;              // 取负
std::string to_string() const;        // "CNY 12.34"，负数为 "-CNY 0.05"
```

必须支持：

```cpp
price * 2 == 2 * price;   // 两个方向的乘法都要有
a + b; a - b; -a; a < b; a == b;
```

### `Account`

| 成员 | 语义 |
|------|------|
| `Account(owner, opening = Money{})` | 初始余额为负 → `invalid_argument` |
| `deposit(amount)` | `amount <= 0` → `invalid_argument` |
| `withdraw(amount)` | `<= 0` → `invalid_argument`；`> balance` → `domain_error` |
| `transfer_to(other, amount)` | 转给自己 → `invalid_argument`；失败时**两边余额都不变** |
| `history()` | 存款为正、取款为负，按时间顺序 |
| `live_accounts()` | `static`，当前存活对象数（构造 +1，析构 -1） |

## 实现提示

- 复合赋值 `+=` 实现算术，`+` 用 `friend Money operator+(Money lhs, const Money& rhs)`
  按值接收左操作数再 `lhs += rhs`：一行代码，复用逻辑，还顺便拿到了「可以移动的临时对象」。
- `<=>` 与 `==` 都用 `= default`：成员是 `long long`，编译器生成的语义就是你要的。
- 只写 `Money operator*(int)` 时 `2 * price` 编译不过，因为成员函数要求左操作数是 `Money`。
  加一个 `friend Money operator*(int, Money)` 即可（或者把两边都写成非成员函数）。
- `explicit` 构造函数挡住 `Money m = 500`，但挡不住 `Money m = Money(500)`——那是显式的，正是我们要的。
- `transfer_to` 先 `withdraw` 再 `deposit`：`withdraw` 抛异常时还没有修改对方账户，
  所以「要么都成功，要么都不变」。
- 静态成员用 `inline static int live_count_ = 0;`（C++17）：类内定义、无需在 .cpp 里再写一遍，
  且全程序只有一个实例。
- 拷贝构造要手动写（因为要计数），拷贝赋值则不必计数——对象已经存在。

## 构建与运行

```bash
cmake -S . -B build && cmake --build build -j
./build/labs/lab05-classes/lab05_demo
ctest --test-dir build -R lab05 --output-on-failure
```

预期 demo 输出（节选）：

```text
coffee: CNY 18.00, tea: CNY 25.00
two coffees: CNY 36.00, with tea: CNY 61.00
difference: CNY 7.00
coffee < tea? yes

alice: CNY 100.00
bob: CNY 0.00
after transfer -> alice: CNY 30.00, bob: CNY 120.00
rejected: insufficient funds: balance CNY 120.00, requested CNY 1000.00
history of bob: CNY 120.00
live accounts: 2
```

## 验收标准

- `ctest -R lab05` 全绿；
- `static_assert(!std::is_convertible_v<long long, Money>)` 通过；
- `2 * price` 与 `price * 2` 都能编译；
- 转账失败后双方余额与 history 均不变；
- `live_accounts()` 在作用域结束后回到初值。

## 思考题

<details>
<summary>1. 为什么 <code>Money</code> 用 <code>long long</code> 存「分」而不是 <code>double</code> 存「元」？</summary>

`double` 是二进制浮点，`0.1 + 0.2 != 0.3`。金额累加会出现 0.01 级别的误差，
对账时是灾难。整数「分」精确、可比较、可哈希，溢出边界也明确（`long long` 约 9.2e16 分）。
只有展示时才转成小数。
</details>

<details>
<summary>2. <code>operator+=</code> 为什么返回 <code>Money&amp;</code> 而不是 <code>Money</code>？</summary>

要支持链式调用 `a += b += c`，并且让 `(a += b) = c` 这种行为与内置类型一致。
返回引用避免一次拷贝；返回 `Money` 会切断与左操作数的联系，`a += b;` 的结果就丢了。
</details>

<details>
<summary>3. <code>transfer_to</code> 为什么先取款再存款，而不是反过来？</summary>

为了**失败时不留半成品**。先存款再取款的话，取款可能因余额不足抛异常，
此时对方已经多了一笔钱。先取款则异常发生在任何修改之前。
更严谨的做法是「检查双方前置条件 → 再修改」，或者用事务式的两阶段提交。
</details>

<details>
<summary>4. <code>live_accounts()</code> 是 <code>static</code> 的，它能访问 <code>balance_</code> 吗？</summary>

不能。静态成员函数没有 `this`，只能访问静态成员。反过来，非静态成员函数可以随意访问静态成员。
这也是为什么计数器要声明成 `static` 数据成员：它描述的是「类」的状态，不是某个账户的状态。
</details>

<details>
<summary>5. <code>Account</code> 的拷贝构造为什么要手动写？</summary>

默认拷贝构造会逐成员拷贝（包括 `history_`），语义上没问题，但它**不会**增加 `live_count_`。
手动写一份（成员初始化列表 + `++live_count_`）既保持了深拷贝语义，又维持了计数正确。
注意这已经是「Rule of Three」的雏形：自定义了析构/拷贝，就要把三者一起考虑。
</details>
