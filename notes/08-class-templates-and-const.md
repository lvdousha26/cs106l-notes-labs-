# 08 · Class Templates & Const Correctness

> 2026 Fall 第 8 讲 · [课件](https://web.stanford.edu/class/cs106l/lectures/2026Fall-08-TemplateClasses.pdf)
> 一句话：类模板是「生成类型的配方」，`const` 是「写进类型的只读承诺」。

## 这一讲想解决什么问题

`Matrix` 存 `int` 和存 `double` 的逻辑完全一样，如果写两遍，任何 bug 都要修两次。
类模板让编译器替你生成 `Matrix<int>`、`Matrix<double>`。与此同时，`const` 决定了这些
生成的类型能不能在只读上下文里使用——两者结合，才有真正可复用的容器。

## 定义与实例化

```cpp
template <typename T>
class Matrix {
 public:
  Matrix(std::size_t rows, std::size_t cols, const T& fill = T{})
      : rows_(rows), cols_(cols), data_(rows * cols, fill) {}

  T& operator()(std::size_t r, std::size_t c) { return data_[r * cols_ + c]; }
  const T& operator()(std::size_t r, std::size_t c) const { return data_[r * cols_ + c]; }

 private:
  std::size_t rows_ = 0;
  std::size_t cols_ = 0;
  std::vector<T> data_;
};
```

`Matrix` 本身**不是类型**，是模板。`Matrix<int>`、`Matrix<double>` 才是类型，而且它们之间
没有任何继承关系——是两个独立的类。

### 隐式实例化

```cpp
Matrix<int> a(2, 2, 0);        // 编译器在这里实例化 Matrix<int>
Matrix<double> b(2, 2, 0.0);   // 另一个独立的类
```

### 显式实例化

```cpp
// matrix.cpp —— 只在这里生成所有成员
template class Matrix<int>;
template class Matrix<double>;
```

配合头文件里的 `extern template class Matrix<int>;`，可以让其他翻译单元不重复生成，
减少编译时间和代码体积。

## 成员函数是惰性实例化的

模板类里**只有被调用的成员函数**才会被实例化：

```cpp
Matrix<std::string> names(2, 2, "x");
names(0, 0);          // 只实例化 operator() 和构造函数
// names + names;     // 如果 Matrix 没有定义 operator+，这行才会报错
```

这带来一个有用的后果：你可以为「部分类型」提供不完整的接口。比如 `sum()` 要求 `T` 支持 `+=`，
`transpose()` 只要求可赋值——`Matrix<std::string>` 能转置，但如果你没调用 `sum()`，
编译器就不会因为 `std::string` 不能 `-` 之类的问题报错。

反过来，这也意味着**错误信息出现在调用点**，而不是模板定义处。这是模板报错难读的根本原因。

## 依赖名与 `typename`

```cpp
template <typename T>
void print_first(const std::vector<T>& v) {
  typename std::vector<T>::const_iterator it = v.begin();
  // ^^^^^^^^ 告诉编译器：const_iterator 是一个类型，不是静态成员
}
```

编译器在解析模板时不知道 `T` 是什么，也就无法判断 `std::vector<T>::const_iterator`
是类型还是变量。`typename` 消除这个歧义。C++20 起，在很多上下文里可以省略，
但显式写永远安全。

## 类模板的静态成员

每个实例化**各有一份**静态成员：

```cpp
template <typename T>
class Counter {
 public:
  static int count;
};
template <typename T> int Counter<T>::count = 0;

Counter<int>::count = 1;
Counter<double>::count = 2;    // 完全独立的变量
```

`inline static` 让它可以在类内定义，无需额外的 `.cpp` 定义。

## 默认模板参数

```cpp
template <typename T, typename Compare = std::less<T>>
class SortedBag { /* ... */ };

SortedBag<int> a;                                  // Compare = std::less<int>
SortedBag<int, std::greater<int>> b;               // 自定义
```

标准库大量使用这个技巧（`std::vector<T, Allocator = std::allocator<T>>`）。

## 特化与偏特化

```cpp
// 全特化：为某个具体类型换一套实现
template <>
class Matrix<bool> {
  // 按位压缩存储
};

// 偏特化：为一类类型换实现
template <typename T>
class Matrix<T*> {
  // 存指针的矩阵，可能用不同的拷贝语义
};
```

`std::vector<bool>` 就是全特化，它按位存储，代价是 `operator[]` 返回代理对象而不是 `bool&`
（详见 [05 Containers](05-containers.md)）。

特化是「接口相同、实现不同」，要谨慎使用：它破坏了「模板对所有类型行为一致」的直觉。

## 别名模板

```cpp
template <typename T>
using Grid = std::vector<std::vector<T>>;

Grid<int> g;    // std::vector<std::vector<int>>
```

`typedef` 做不到这件事（它不能带模板参数）。别名模板在泛型代码里非常常用。

## CTAD：类模板参数推导（C++17）

```cpp
std::pair p{1, 2.0};            // pair<int, double>
std::vector v{1, 2, 3};         // vector<int>
Matrix m(2, 2, {1, 2, 3, 4});   // 需要 deduction guide 才能推成 Matrix<int>
```

编译器从构造函数实参反推模板参数。对于自定义类，可以显式写推导指引：

```cpp
template <typename T>
Matrix(std::size_t, std::size_t, std::initializer_list<T>) -> Matrix<T>;
```

注意 CTAD 只对「从构造函数参数能唯一确定」的情况有效，推不出来就还是得写 `Matrix<int>`。

## `const` 正确性

### 三个层次

```cpp
const int* p1;         // 指向 const int，p1 可以改指向
int* const p2 = &x;    // const 指针，指向的内容可改
const int* const p3 = &x;  // 都不能改
```

读法：从右往左读，`const` 修饰它左边的东西（如果左边没有，修饰右边）。

### 成员函数对

```cpp
class Buffer {
 public:
  char& operator[](std::size_t i) { return data_[i]; }
  const char& operator[](std::size_t i) const { return data_[i]; }
};
```

两个版本返回类型不同（`char&` vs `const char&`），编译器按对象的 const 性选择。
只写一个版本会有一半场景不可用。

### 按值 vs 按 `const&`

```cpp
void by_value(std::string s);          // 拷贝一份，函数内随便改，不影响调用方
void by_const_ref(const std::string& s);  // 不拷贝，只读
void by_ref(std::string& s);           // 不拷贝，可修改调用方对象
```

| 场景 | 选择 |
|------|------|
| 小对象（`int`、`double`、指针） | 按值 |
| 大对象只读 | `const T&` |
| 需要修改调用方对象 | `T&` |
| 需要拷贝后修改（如排序） | 按值 + `std::move` 进来 |

### `const` 与模板

```cpp
template <typename T>
void inspect(const T& value) {
  // T 可能是 int、std::string、const char*...
  // const T& 保证不修改，但对指针类型，const 修饰的是指针本身，不是指向的对象
}
```

`const T&` 里的 `const` 是**顶层 const**：对 `T = char*`，它得到 `char* const&`，
指针不能改，但 `*value` 可以改。想在模板里表达「指向的对象也不可变」，需要额外的约束
（concepts 或 `std::is_const`）。

## 陷阱

- 模板定义放在 `.cpp` 里 → 其他翻译单元看不到定义 → 链接错误 `undefined reference`。
- 每个实例化都生成一份代码：`Matrix<int>`、`Matrix<double>`、`Matrix<float>`… 会让二进制膨胀。
- 错误信息在实例化点爆发，动辄几百行；用 concepts 约束可以把错误提前并简化。
- 偏特化容易让人误以为「所有 T 走同一套逻辑」，实际行为可能不一致。
- `const` 成员函数返回非 const 引用（通过 `const_cast` 或 `mutable`）会悄悄破坏承诺。
- 把 `const` 加在返回值上（`const T f()`）几乎总是无意义的，还会阻止移动。

## 自测题

<details>
<summary>1. <code>Matrix&lt;int&gt;</code> 和 <code>Matrix&lt;double&gt;</code> 是什么关系？</summary>

没有任何关系。它们是编译器从同一个模板生成的两个独立类，既不共享基类，也不能互相转换。
共享的只有「源代码形状」，二进制层面是两份代码。
</details>

<details>
<summary>2. 为什么类模板的定义通常必须放在头文件？</summary>

实例化需要完整定义。其他翻译单元只看到声明时，无法为 `Matrix<int>` 生成代码，
链接阶段就找不到符号。除非用显式实例化把生成收敛到某个 `.cpp`，否则只能放头文件。
</details>

<details>
<summary>3. 只声明不调用的成员函数会被实例化吗？</summary>

不会。标准要求成员函数「被使用」时才实例化。这让 `Matrix<std::string>` 可以存在，
即使某些成员函数对 `std::string` 不合法——只要你不调用它们。
</details>

<details>
<summary>4. 为什么 <code>const Matrix&amp;</code> 上调用 <code>transpose()</code> 要求它是 const 成员函数？</summary>

`const` 对象只能调用 `const` 成员函数。`transpose()` 不修改原矩阵、只返回新对象，
本就应该标 `const`；不标的话，只读引用上连转置都做不了，接口可用性大打折扣。
</details>

<details>
<summary>5. <code>template &lt;typename T&gt; void f(T x)</code> 传 <code>const int</code> 时 <code>T</code> 是什么？</summary>

`T = int`。按值传参时顶层 `const` 被丢弃（函数内操作的是副本，const 没有意义）。
如果写 `f(T& x)`，`T` 会推导为 `const int`，从而保留 const。
</details>

## 延伸

- [cppreference: Class templates](https://en.cppreference.com/w/cpp/language/class_template)
- [cppreference: Template argument deduction](https://en.cppreference.com/w/cpp/language/template_argument_deduction)
- 配套实验：[lab06 · 类模板与 const 正确性](../labs/lab06-class-templates)
