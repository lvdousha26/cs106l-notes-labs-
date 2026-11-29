// Lab 07 — functions, function objects, and lambdas.
//
// A lambda is syntactic sugar for a class with `operator()`:
//
//   auto add = [x](int y) { return x + y; };
//   // ~ struct Add { int x; int operator()(int y) const { return x + y; } };
//
// Everything else follows from that desugaring: captures become data members,
// `mutable` removes the implicit `const` on `operator()`, and a lambda that
// outlives its scope must not hold references to that scope.
//
// `std::function` is type erasure: it stores *any* callable with a matching
// signature, at the cost of an indirect call and a possible heap allocation.
// Templates avoid both, which is why `apply_all` below is a template while
// `filter_words` (whose predicate crosses a .cpp boundary) takes std::function.

#ifndef CS106L_LAB07_SEARCH_HPP_
#define CS106L_LAB07_SEARCH_HPP_

#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace cs106l {

using WordPredicate = std::function<bool(const std::string&)>;

// Accepts a lambda, a function pointer, or a hand-written functor.
std::vector<std::string> filter_words(const std::vector<std::string>& words,
                                      const WordPredicate& predicate);

// Stable sort by length: words of equal length keep their relative order.
std::vector<std::string> sort_by_length(std::vector<std::string> words);

std::map<std::string, int> word_frequencies(const std::vector<std::string>& words);

// Descending by count, ties broken alphabetically. At most `k` entries.
std::vector<std::pair<std::string, int>> top_k(const std::map<std::string, int>& counts,
                                               std::size_t k);

// Template instead of std::function: no type erasure, and `fn` may be inlined.
template <typename Fn>
std::vector<int> apply_all(const std::vector<int>& values, Fn fn) {
  std::vector<int> result;
  result.reserve(values.size());
  for (const int value : values) result.push_back(fn(value));
  return result;
}

// Returns a closure that owns a copy of `factor`; safe to use after this
// function returns because nothing is captured by reference.
std::function<int(int)> make_multiplier(int factor);

// Returns a stateful closure. The state lives inside the lambda object, so two
// counters are independent; `mutable` is required because `operator()` is
// const by default and we modify the captured `count`.
std::function<int()> make_counter(int start = 0);

}  // namespace cs106l

#endif  // CS106L_LAB07_SEARCH_HPP_
