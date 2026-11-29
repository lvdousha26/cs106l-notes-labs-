#include "matrix.hpp"

#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "test_framework.hpp"

using cs106l::clamp_value;
using cs106l::identity;
using cs106l::Matrix;

TEST(Matrix, ConstructionAndElementAccess) {
  Matrix<int> m(2, 3, 7);
  CHECK_EQ(m.rows(), 2u);
  CHECK_EQ(m.cols(), 3u);
  CHECK_EQ(m.size(), 6u);
  CHECK_EQ(m(0, 0), 7);
  CHECK_EQ(m(1, 2), 7);

  m(1, 2) = 42;
  CHECK_EQ(m(1, 2), 42);
  CHECK_EQ(m(0, 0), 7);  // row-major indexing did not bleed into neighbours
}

TEST(Matrix, InitializerListRequiresExactSize) {
  Matrix<int> m(2, 2, {1, 2, 3, 4});
  CHECK_EQ(m(0, 1), 2);
  CHECK_EQ(m(1, 0), 3);
  CHECK_THROWS(Matrix<int>(2, 2, {1, 2, 3}), std::invalid_argument);
}

TEST(Matrix, DeductionGuide) {
  static_assert(std::is_same_v<decltype(Matrix(2, 2, {1, 2, 3, 4})), Matrix<int>>);
  static_assert(std::is_same_v<decltype(Matrix(2, 2, {1.0, 2.0, 3.0, 4.0})), Matrix<double>>);
  CHECK(true);
}

TEST(Matrix, AtThrowsOutOfRange) {
  Matrix<int> m(2, 2, 1);
  CHECK_EQ(m.at(1, 1), 1);
  CHECK_THROWS(m.at(2, 0), std::out_of_range);
  CHECK_THROWS(m.at(0, 2), std::out_of_range);
}

TEST(Matrix, AdditionRequiresSameShape) {
  Matrix<int> a(2, 2, {1, 2, 3, 4});
  Matrix<int> b(2, 2, {10, 20, 30, 40});
  CHECK_EQ(a + b, Matrix<int>(2, 2, {11, 22, 33, 44}));

  Matrix<int>& ref = (a += b);
  CHECK_EQ(&ref, &a);
  CHECK_EQ(a(0, 0), 11);

  Matrix<int> wrong(2, 3, 0);
  CHECK_THROWS(a += wrong, std::invalid_argument);
}

TEST(Matrix, UnaryMinusAndTranspose) {
  Matrix<int> m(2, 3, {1, 2, 3, 4, 5, 6});
  CHECK_EQ(-m, Matrix<int>(2, 3, {-1, -2, -3, -4, -5, -6}));

  const Matrix<int> transposed = m.transpose();
  CHECK_EQ(transposed.rows(), 3u);
  CHECK_EQ(transposed.cols(), 2u);
  CHECK_EQ(transposed(0, 0), 1);
  CHECK_EQ(transposed(0, 1), 4);  // m(1,0)
  CHECK_EQ(transposed(2, 1), 6);  // m(1,2)
}

TEST(Matrix, SumWorksForSeveralTypes) {
  CHECK_EQ(Matrix<int>(2, 2, {1, 2, 3, 4}).sum(), 10);
  CHECK_NEAR(Matrix<double>(2, 2, {1.5, 2.5, 3.0, 3.0}).sum(), 10.0, 1e-12);

  Matrix<std::string> words(1, 3, {"a", "b", "c"});
  CHECK_EQ(words.sum(), "abc");  // the template only needs T{} and +=
}

TEST(Matrix, CopyIsDeep) {
  Matrix<int> original(1, 2, {1, 2});
  Matrix<int> copy = original;
  copy(0, 0) = 99;
  CHECK_EQ(original(0, 0), 1);
  CHECK_NE(original, copy);
}

TEST(Matrix, ConstMatrixIsReadOnly) {
  Matrix<int> mutable_matrix(1, 1, {5});
  const Matrix<int>& view = mutable_matrix;

  static_assert(std::is_same_v<decltype(view(0, 0)), const int&>);
  static_assert(std::is_same_v<decltype(view.at(0, 0)), const int&>);
  static_assert(std::is_same_v<decltype(mutable_matrix(0, 0)), int&>);

  CHECK_EQ(view(0, 0), 5);
  CHECK_EQ(view.at(0, 0), 5);
  CHECK_EQ(view.sum(), 5);
  CHECK_EQ(view.transpose(), Matrix<int>(1, 1, {5}));
}

TEST(Matrix, Streaming) {
  std::ostringstream os;
  os << Matrix<int>(2, 3, {1, 2, 3, 4, 5, 6});
  CHECK_EQ(os.str(), "Matrix(2x3)[1 2 3; 4 5 6]");
}

TEST(FreeFunctions, Identity) {
  const Matrix<int> eye = identity<int>(3);
  CHECK_EQ(eye(0, 0), 1);
  CHECK_EQ(eye(1, 1), 1);
  CHECK_EQ(eye(0, 1), 0);
  CHECK_EQ(eye.sum(), 3);
}

TEST(FreeFunctions, ClampIsGenericAndOrderAgnostic) {
  CHECK_EQ(clamp_value(12, 0, 10), 10);
  CHECK_EQ(clamp_value(-1, 0, 10), 0);
  CHECK_EQ(clamp_value(5, 0, 10), 5);
  CHECK_EQ(clamp_value(5, 10, 0), 5);  // swapped bounds are normalised

  CHECK_NEAR(clamp_value(0.25, 0.0, 1.0), 0.25, 1e-12);
  CHECK_EQ(clamp_value(std::string("m"), std::string("a"), std::string("z")), "m");
  CHECK_EQ(clamp_value(std::string("zz"), std::string("a"), std::string("z")), "z");
}
