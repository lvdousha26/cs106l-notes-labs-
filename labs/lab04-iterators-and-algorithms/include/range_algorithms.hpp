// Lab 04 — iterators are the interface between containers and algorithms.
//
// `std::sort`, `std::find`, `std::accumulate` know nothing about `std::vector`.
// They only require "something that can be incremented and dereferenced", i.e.
// a pair of iterators. That is why the same algorithm also works on a linked
// list, a raw array, a stream, or the hand-written `IntRange` below.
//
// Writing an iterator by hand is the fastest way to internalise the contract:
//   * `iterator_category` tells algorithms what they may assume (single pass vs.
//     multi pass vs. random access);
//   * `value_type` / `difference_type` let them declare local variables;
//   * returning `int` by value from `operator*` means this is an *input*
//     iterator, not a forward iterator (which must return a real reference).

#ifndef CS106L_LAB04_ITERATORS_HPP_
#define CS106L_LAB04_ITERATORS_HPP_

#include <cstddef>
#include <istream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace cs106l {

// Half-open integer range [first, last), usable in range-for and with any
// standard algorithm that accepts input iterators.
class IntRange {
 public:
  class iterator {
   public:
    using iterator_category = std::input_iterator_tag;
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using pointer = void;
    using reference = int;

    explicit iterator(int value = 0) : value_(value) {}

    int operator*() const { return value_; }

    iterator& operator++() {
      ++value_;
      return *this;
    }

    iterator operator++(int) {
      iterator copy = *this;
      ++value_;
      return copy;
    }

    friend bool operator==(const iterator& lhs, const iterator& rhs) {
      return lhs.value_ == rhs.value_;
    }
    friend bool operator!=(const iterator& lhs, const iterator& rhs) { return !(lhs == rhs); }

   private:
    int value_ = 0;
  };

  IntRange(int first, int last) : first_(first), last_(last) {}

  // A "reversed" range (first > last) is empty rather than an infinite loop:
  // begin() collapses onto end().
  iterator begin() const { return iterator(first_ < last_ ? first_ : last_); }
  iterator end() const { return iterator(last_); }
  std::size_t size() const {
    return last_ > first_ ? static_cast<std::size_t>(last_ - first_) : 0u;
  }

 private:
  int first_ = 0;
  int last_ = 0;
};

// Parses "1, 2,3" / "-5 10" into ints. Throws std::invalid_argument on any
// token that is not a valid int.
std::vector<int> parse_int_list(std::string_view text);

// Reads whitespace-separated ints with std::istream_iterator, stopping at the
// first non-integer token.
std::vector<int> read_ints(std::istream& input);

int sum_of_squares(const std::vector<int>& values);

// Sorts, removes duplicates and shrinks the vector. Returns by value so the
// caller can write `auto v = sorted_unique(std::move(v));`.
std::vector<int> sorted_unique(std::vector<int> values);

bool has_duplicate(const std::vector<int>& values);

// Copies the elements satisfying `predicate`. The return type is deduced from
// the iterator's value_type, so this works for any container of copyable Ts.
template <typename InputIt, typename Predicate>
std::vector<std::iter_value_t<InputIt>> collect_if(InputIt first, InputIt last,
                                                   Predicate predicate) {
  std::vector<std::iter_value_t<InputIt>> result;
  for (; first != last; ++first) {
    if (predicate(*first)) result.push_back(*first);
  }
  return result;
}

// Indices of the elements satisfying `predicate`, using iterator arithmetic
// instead of a hand-maintained counter.
template <typename Predicate>
std::vector<std::size_t> indices_where(const std::vector<int>& values, Predicate predicate) {
  std::vector<std::size_t> indices;
  for (auto it = values.begin(); it != values.end(); ++it) {
    if (predicate(*it)) {
      indices.push_back(static_cast<std::size_t>(std::distance(values.begin(), it)));
    }
  }
  return indices;
}

}  // namespace cs106l

#endif  // CS106L_LAB04_ITERATORS_HPP_
