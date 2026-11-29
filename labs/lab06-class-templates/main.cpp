#include <iostream>
#include <string>

#include "matrix.hpp"

int main() {
  using cs106l::Matrix;

  Matrix<int> a(2, 3, {1, 2, 3, 4, 5, 6});
  Matrix<int> b(2, 3, 10);

  std::cout << "a          = " << a << '\n';
  std::cout << "b          = " << b << '\n';
  std::cout << "a + b      = " << a + b << '\n';
  std::cout << "-a         = " << -a << '\n';
  std::cout << "a^T        = " << a.transpose() << '\n';
  std::cout << "sum(a)     = " << a.sum() << '\n';

  // Same template, different T: nothing was rewritten.
  Matrix<double> d(2, 2, {1.5, 2.5, 3.5, 4.5});
  std::cout << "d          = " << d << ", sum = " << d.sum() << '\n';
  std::cout << "identity   = " << cs106l::identity<int>(3) << '\n';

  Matrix<std::string> names(2, 2, {"ada", "bob", "cy", "dee"});
  std::cout << "names      = " << names << '\n';

  try {
    a.at(5, 0);
  } catch (const std::out_of_range& e) {
    std::cout << "caught     : " << e.what() << '\n';
  }

  std::cout << "clamp_value(12, 0, 10)   = " << cs106l::clamp_value(12, 0, 10) << '\n';
  std::cout << "clamp_value(-0.5, 0, 1)  = " << cs106l::clamp_value(-0.5, 0.0, 1.0) << '\n';
  std::cout << "clamp_value(\"m\", \"a\", \"z\") = " << cs106l::clamp_value(std::string("m"), std::string("a"),
                                                         std::string("z"))
            << '\n';
  return 0;
}
