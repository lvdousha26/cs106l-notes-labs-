// A deliberately tiny test framework.
//
// Why not Catch2 / GoogleTest? Because a learner reading this repository should
// be able to build it with nothing but a compiler, and because writing the
// framework is itself a decent exercise in translation units, static
// initialization and function objects.
//
// Usage:
//   TEST(Suite, Name) {
//     CHECK(1 + 1 == 2);
//     CHECK_EQ(std::string("ab").size(), 2u);
//     CHECK_THROWS(std::stoi("nope"), std::invalid_argument);
//   }
//
// The test executable is built from tests/*.cpp plus common/test_main.cpp.

#ifndef CS106L_COMMON_TEST_FRAMEWORK_HPP_
#define CS106L_COMMON_TEST_FRAMEWORK_HPP_

#include <functional>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace testfw {

struct TestCase {
  std::string suite;
  std::string name;
  std::function<void()> body;
};

// Function-local static: avoids the static initialization order fiasco when
// registrars from several translation units run during startup.
std::vector<TestCase>& Registry();

class Registrar {
 public:
  Registrar(const char* suite, const char* name, std::function<void()> body);
};

class AssertionFailure : public std::runtime_error {
 public:
  explicit AssertionFailure(const std::string& what) : std::runtime_error(what) {}
};

[[noreturn]] void Fail(const char* file, int line, const std::string& message);

// Returns the number of failed tests; 0 means success.
int RunAll(int argc, char** argv);

namespace detail {

template <typename T>
concept Streamable = requires(std::ostream& os, const T& value) { os << value; };

// Renders values for failure messages. Streamable types print normally;
// ranges print as {a, b, c}; anything else degrades to a placeholder instead
// of failing to compile.
template <typename T>
void Describe(std::ostringstream& os, const T& value) {
  if constexpr (Streamable<T>) {
    os << value;
  } else if constexpr (requires(const T& container) {
                         container.begin();
                         container.end();
                       }) {
    os << '{';
    bool first = true;
    for (const auto& item : value) {
      if (!first) os << ", ";
      first = false;
      Describe(os, item);
    }
    os << '}';
  } else {
    os << "<unprintable>";
  }
}

}  // namespace detail

template <typename A, typename B>
void CheckEq(const A& left, const B& right, const char* left_expr, const char* right_expr,
             const char* file, int line) {
  if (left == right) return;
  std::ostringstream os;
  os << "CHECK_EQ(" << left_expr << ", " << right_expr << ")\n"
     << "    left  = ";
  detail::Describe(os, left);
  os << "\n    right = ";
  detail::Describe(os, right);
  Fail(file, line, os.str());
}

template <typename A, typename B>
void CheckNe(const A& left, const B& right, const char* left_expr, const char* right_expr,
             const char* file, int line) {
  if (!(left == right)) return;
  std::ostringstream os;
  os << "CHECK_NE(" << left_expr << ", " << right_expr << ")\n"
     << "    both  = ";
  detail::Describe(os, left);
  Fail(file, line, os.str());
}

template <typename A, typename B>
void CheckNear(const A& left, const B& right, double tolerance, const char* left_expr,
               const char* right_expr, const char* file, int line) {
  const double diff = static_cast<double>(left) - static_cast<double>(right);
  const double abs_diff = diff < 0 ? -diff : diff;
  if (abs_diff <= tolerance) return;
  std::ostringstream os;
  os << "CHECK_NEAR(" << left_expr << ", " << right_expr << ", " << tolerance << ")\n"
     << "    diff  = " << abs_diff;
  Fail(file, line, os.str());
}

template <typename Exception, typename Callable>
void CheckThrows(Callable&& callable, const char* expr, const char* file, int line) {
  bool threw_expected = false;
  try {
    callable();
  } catch (const Exception&) {
    threw_expected = true;
  } catch (const std::exception& e) {
    Fail(file, line, std::string("CHECK_THROWS(") + expr +
                         "): threw the wrong exception type: " + e.what());
  } catch (...) {
    Fail(file, line, std::string("CHECK_THROWS(") + expr + "): threw a non-std exception");
  }
  if (!threw_expected) {
    Fail(file, line, std::string("CHECK_THROWS(") + expr + "): did not throw");
  }
}

}  // namespace testfw

#define TESTFW_DETAIL_CONCAT_IMPL(a, b) a##b
#define TESTFW_DETAIL_CONCAT(a, b) TESTFW_DETAIL_CONCAT_IMPL(a, b)

// Defines a test function and registers it through a file-scope static object.
#define TEST(suite, name)                                                              \
  static void TESTFW_DETAIL_CONCAT(testfw_body_, __LINE__)();                          \
  static ::testfw::Registrar TESTFW_DETAIL_CONCAT(testfw_reg_, __LINE__)(              \
      #suite, #name, &TESTFW_DETAIL_CONCAT(testfw_body_, __LINE__));                   \
  static void TESTFW_DETAIL_CONCAT(testfw_body_, __LINE__)()

#define CHECK(cond)                                                             \
  do {                                                                          \
    if (!(cond)) ::testfw::Fail(__FILE__, __LINE__, "CHECK(" #cond ")");        \
  } while (false)

#define CHECK_EQ(left, right) \
  ::testfw::CheckEq((left), (right), #left, #right, __FILE__, __LINE__)

#define CHECK_NE(left, right) \
  ::testfw::CheckNe((left), (right), #left, #right, __FILE__, __LINE__)

#define CHECK_NEAR(left, right, tolerance) \
  ::testfw::CheckNear((left), (right), (tolerance), #left, #right, __FILE__, __LINE__)

#define CHECK_THROWS(expr, Exception) \
  ::testfw::CheckThrows<Exception>([&] { expr; }, #expr, __FILE__, __LINE__)

#endif  // CS106L_COMMON_TEST_FRAMEWORK_HPP_
