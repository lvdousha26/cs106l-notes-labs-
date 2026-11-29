// Lab 06 — class templates + const correctness.
//
// A class template is a *recipe for a type*, not a type: `Matrix<int>` and
// `Matrix<double>` are unrelated classes generated from the same code. Two
// consequences matter here:
//
//   1. Everything the template needs must be visible where it is instantiated,
//      which is why this lab is header-only.
//   2. The member functions you never call are never instantiated, so a
//      `Matrix<std::string>` can exist as long as you do not call `+=`.
//
// Const correctness is the other half: a `const Matrix<T>&` must let you read
// elements but not write them, so `operator()` and `at()` come in pairs.

#ifndef CS106L_LAB06_MATRIX_HPP_
#define CS106L_LAB06_MATRIX_HPP_

#include <cstddef>
#include <initializer_list>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace cs106l {

template <typename T>
class Matrix {
 public:
  Matrix() = default;

  Matrix(std::size_t rows, std::size_t cols, const T& fill = T{})
      : rows_(rows), cols_(cols), data_(rows * cols, fill) {}

  // Row-major initializer list; the size must match exactly.
  Matrix(std::size_t rows, std::size_t cols, std::initializer_list<T> values)
      : rows_(rows), cols_(cols), data_(values) {
    if (data_.size() != rows_ * cols_) {
      throw std::invalid_argument("Matrix: expected " + std::to_string(rows_ * cols_) +
                                  " values, got " + std::to_string(data_.size()));
    }
  }

  std::size_t rows() const noexcept { return rows_; }
  std::size_t cols() const noexcept { return cols_; }
  std::size_t size() const noexcept { return data_.size(); }
  bool empty() const noexcept { return data_.empty(); }

  // Unchecked access: fast path for loops that already know the bounds.
  T& operator()(std::size_t row, std::size_t col) { return data_[index(row, col)]; }
  const T& operator()(std::size_t row, std::size_t col) const { return data_[index(row, col)]; }

  // Checked access: the only way to get a std::out_of_range instead of UB.
  T& at(std::size_t row, std::size_t col) { return data_[checked_index(row, col)]; }
  const T& at(std::size_t row, std::size_t col) const { return data_[checked_index(row, col)]; }

  Matrix& operator+=(const Matrix& other) {
    require_same_shape(other);
    for (std::size_t i = 0; i < data_.size(); ++i) data_[i] += other.data_[i];
    return *this;
  }

  Matrix operator-() const {
    Matrix result = *this;
    for (T& value : result.data_) value = -value;
    return result;
  }

  Matrix transpose() const {
    Matrix result(cols_, rows_);
    for (std::size_t r = 0; r < rows_; ++r) {
      for (std::size_t c = 0; c < cols_; ++c) {
        result(c, r) = (*this)(r, c);
      }
    }
    return result;
  }

  // Requires T to be default-constructible and support +=.
  T sum() const {
    T total{};
    for (const T& value : data_) total += value;
    return total;
  }

  friend bool operator==(const Matrix&, const Matrix&) = default;

  friend Matrix operator+(Matrix lhs, const Matrix& rhs) { return lhs += rhs; }

  friend std::ostream& operator<<(std::ostream& os, const Matrix& matrix) {
    os << "Matrix(" << matrix.rows_ << 'x' << matrix.cols_ << ")[";
    for (std::size_t r = 0; r < matrix.rows_; ++r) {
      if (r != 0) os << "; ";
      for (std::size_t c = 0; c < matrix.cols_; ++c) {
        if (c != 0) os << ' ';
        os << matrix(r, c);
      }
    }
    return os << ']';
  }

 private:
  std::size_t index(std::size_t row, std::size_t col) const noexcept { return row * cols_ + col; }

  std::size_t checked_index(std::size_t row, std::size_t col) const {
    if (row >= rows_ || col >= cols_) {
      throw std::out_of_range("Matrix::at: (" + std::to_string(row) + ", " + std::to_string(col) +
                              ") is outside " + std::to_string(rows_) + "x" +
                              std::to_string(cols_));
    }
    return index(row, col);
  }

  void require_same_shape(const Matrix& other) const {
    if (rows_ != other.rows_ || cols_ != other.cols_) {
      throw std::invalid_argument("Matrix: shape mismatch " + std::to_string(rows_) + "x" +
                                  std::to_string(cols_) + " vs " + std::to_string(other.rows_) +
                                  "x" + std::to_string(other.cols_));
    }
  }

  std::size_t rows_ = 0;
  std::size_t cols_ = 0;
  std::vector<T> data_;
};

// Deduction guide so `Matrix m(2, 2, {1, 2, 3, 4})` infers Matrix<int>.
template <typename T>
Matrix(std::size_t, std::size_t, std::initializer_list<T>) -> Matrix<T>;

// Function templates: the same body works for any T with the required
// operations, and the compiler generates one instantiation per type used.
template <typename T>
T clamp_value(T value, T low, T high) {
  if (high < low) std::swap(high, low);
  if (value < low) return low;
  if (high < value) return high;
  return value;
}

template <typename T>
Matrix<T> identity(std::size_t n) {
  Matrix<T> result(n, n, T{});
  for (std::size_t i = 0; i < n; ++i) result(i, i) = T{1};
  return result;
}

}  // namespace cs106l

#endif  // CS106L_LAB06_MATRIX_HPP_
