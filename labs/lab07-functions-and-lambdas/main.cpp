#include <iostream>
#include <string>
#include <vector>

#include "search.hpp"

namespace {

bool starts_with_s(const std::string& word) {
  return !word.empty() && word.front() == 's';
}

}  // namespace

int main() {
  const std::vector<std::string> words = {"stream",    "string", "vector", "map",  "set",
                                          "algorithm", "stack",  "queue",  "sort", "stable"};
  std::cout << "words:";
  for (const auto& word : words) std::cout << ' ' << word;
  std::cout << "\n\n";

  // 1. A lambda that captures a local by value.
  // 刻意写成非 const：const 整型常量可能不需要被捕获（clang 会警告）。
  std::size_t min_length = 6;
  const auto long_words = cs106l::filter_words(
      words, [min_length](const std::string& w) { return w.size() >= min_length; });
  std::cout << "length >= " << min_length << ":";
  for (const auto& word : long_words) std::cout << ' ' << word;
  std::cout << '\n';

  // 2. A plain function pointer is a valid std::function too.
  const auto s_words = cs106l::filter_words(words, starts_with_s);
  std::cout << "starts with s:";
  for (const auto& word : s_words) std::cout << ' ' << word;
  std::cout << '\n';

  // 3. Sorting with a comparator, and the first three entries of a leaderboard.
  std::cout << "\nby length:";
  for (const auto& word : cs106l::sort_by_length(words)) std::cout << ' ' << word;

  std::cout << "\ntop 3 by frequency:";
  for (const auto& [word, count] : cs106l::top_k(cs106l::word_frequencies(words), 3)) {
    std::cout << ' ' << word << '(' << count << ')';
  }

  // 4. Transformations: the lambda is inlined because apply_all is a template.
  const auto squares = cs106l::apply_all({1, 2, 3, 4}, [](int x) { return x * x; });
  std::cout << "\nsquares:";
  for (int value : squares) std::cout << ' ' << value;

  // 5. Closures own their state.
  const auto triple = cs106l::make_multiplier(3);
  const auto double_it = cs106l::make_multiplier(2);
  std::cout << "\ntriple(7) = " << triple(7) << ", double(7) = " << double_it(7) << '\n';

  auto counter = cs106l::make_counter(10);
  auto other = cs106l::make_counter();
  std::cout << "counter: " << counter() << ' ' << counter() << ' ' << counter()
            << " | other: " << other() << '\n';
  return 0;
}
