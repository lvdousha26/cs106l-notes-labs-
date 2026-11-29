#include "range_algorithms.hpp"

#include <algorithm>
#include <iterator>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "test_framework.hpp"

using cs106l::collect_if;
using cs106l::indices_where;
using cs106l::IntRange;
using cs106l::parse_int_list;

TEST(Iterators, TraitAreCorrect) {
  using Iter = IntRange::iterator;
  static_assert(std::is_same_v<std::iterator_traits<Iter>::value_type, int>);
  static_assert(std::is_same_v<std::iterator_traits<Iter>::difference_type, std::ptrdiff_t>);
  static_assert(std::is_same_v<std::iterator_traits<Iter>::iterator_category,
                               std::input_iterator_tag>);
  CHECK_EQ(std::distance(IntRange(0, 7).begin(), IntRange(0, 7).end()), 7);
}

TEST(Iterators, RangeForWorks) {
  int sum = 0;
  for (int value : IntRange(1, 6)) sum += value;
  CHECK_EQ(sum, 15);
}

TEST(Iterators, EmptyAndReversedRangesAreEmpty) {
  int count = 0;
  for (int value : IntRange(5, 5)) {
    (void)value;
    ++count;
  }
  CHECK_EQ(count, 0);

  for (int value : IntRange(5, 1)) {
    (void)value;
    ++count;
  }
  CHECK_EQ(count, 0);
  CHECK_EQ(IntRange(5, 1).size(), 0u);
}

TEST(Iterators, StandardAlgorithmsAcceptTheRange) {
  const IntRange range(10, 20);
  CHECK_EQ(std::accumulate(range.begin(), range.end(), 0), 145);
  CHECK(std::find(range.begin(), range.end(), 15) != range.end());
  CHECK(std::find(range.begin(), range.end(), 99) == range.end());

  const std::vector<int> evens = collect_if(range.begin(), range.end(),
                                            [](int value) { return value % 2 == 0; });
  CHECK_EQ(evens.size(), 5u);
  CHECK_EQ(evens.front(), 10);
  CHECK_EQ(evens.back(), 18);
}

TEST(Iterators, CollectIfOnVector) {
  const std::vector<std::string> words = {"hi", "there", "ok", "yes"};
  const auto long_words =
      collect_if(words.begin(), words.end(), [](const std::string& w) { return w.size() > 2; });
  CHECK_EQ(long_words.size(), 2u);
  CHECK_EQ(long_words[0], "there");
  CHECK_EQ(long_words[1], "yes");
}

TEST(Iterators, IndicesWhereUsesIteratorArithmetic) {
  const std::vector<int> values = {5, -2, 7, -9, 0};
  CHECK_EQ(indices_where(values, [](int v) { return v < 0; }),
           (std::vector<std::size_t>{1, 3}));
  CHECK_EQ(indices_where(values, [](int v) { return v > 100; }).size(), 0u);
}

TEST(Algorithms, ParseIntListAcceptsCommasAndSpaces) {
  CHECK_EQ(parse_int_list("1,2,3"), (std::vector<int>{1, 2, 3}));
  CHECK_EQ(parse_int_list(" 4 5  6 "), (std::vector<int>{4, 5, 6}));
  CHECK_EQ(parse_int_list("1, 2 ,3"), (std::vector<int>{1, 2, 3}));
  CHECK_EQ(parse_int_list("-7"), (std::vector<int>{-7}));
  CHECK_EQ(parse_int_list("").size(), 0u);
  CHECK_EQ(parse_int_list(" , ").size(), 0u);
}

TEST(Algorithms, ParseIntListRejectsGarbage) {
  CHECK_THROWS(parse_int_list("1,x"), std::invalid_argument);
  CHECK_THROWS(parse_int_list("12abc"), std::invalid_argument);
  CHECK_THROWS(parse_int_list("--1"), std::invalid_argument);
  CHECK_THROWS(parse_int_list("1,,x"), std::invalid_argument);
}

TEST(Algorithms, ReadIntsStopsAtFirstNonInteger) {
  std::istringstream input("1 2 3 x 4");
  CHECK_EQ(cs106l::read_ints(input), (std::vector<int>{1, 2, 3}));

  std::istringstream empty("");
  CHECK_EQ(cs106l::read_ints(empty).size(), 0u);
}

TEST(Algorithms, SumOfSquares) {
  CHECK_EQ(cs106l::sum_of_squares({}), 0);
  CHECK_EQ(cs106l::sum_of_squares({1, 2, 3}), 14);
  CHECK_EQ(cs106l::sum_of_squares({-2, 2}), 8);
}

TEST(Algorithms, SortedUniqueShrinksAndSorts) {
  CHECK_EQ(cs106l::sorted_unique({3, 1, 3, 2, 1}), (std::vector<int>{1, 2, 3}));
  CHECK_EQ(cs106l::sorted_unique({}), (std::vector<int>{}));
  CHECK_EQ(cs106l::sorted_unique({5, 5, 5}), (std::vector<int>{5}));
}

TEST(Algorithms, HasDuplicate) {
  CHECK(!cs106l::has_duplicate({}));
  CHECK(!cs106l::has_duplicate({1}));
  CHECK(!cs106l::has_duplicate({3, 1, 2}));
  CHECK(cs106l::has_duplicate({3, 1, 3}));
}
