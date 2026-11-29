#include "search.hpp"

#include <string>
#include <utility>
#include <vector>

#include "test_framework.hpp"

using cs106l::apply_all;
using cs106l::filter_words;
using cs106l::make_counter;
using cs106l::make_multiplier;
using cs106l::sort_by_length;
using cs106l::top_k;
using cs106l::word_frequencies;

namespace {

bool is_short(const std::string& word) { return word.size() <= 3; }

struct StartsWith {
  char letter;
  bool operator()(const std::string& word) const {
    return !word.empty() && word.front() == letter;
  }
};

const std::vector<std::string> kWords = {"alpha", "be", "cat", "delta", "e", "fox"};

}  // namespace

TEST(Lambdas, FilterWithCapturedThreshold) {
  std::size_t min_length = 3;  // non-const: the capture must be real
  const auto long_words = filter_words(kWords, [min_length](const std::string& word) {
    return word.size() >= min_length;
  });
  CHECK_EQ(long_words, (std::vector<std::string>{"alpha", "cat", "delta", "fox"}));
}

TEST(Lambdas, FilterWithFunctionPointerAndFunctor) {
  CHECK_EQ(filter_words(kWords, is_short), (std::vector<std::string>{"be", "cat", "e", "fox"}));
  CHECK_EQ(filter_words(kWords, StartsWith{'d'}), (std::vector<std::string>{"delta"}));
  CHECK_EQ(filter_words(kWords, [](const std::string&) { return false; }).size(), 0u);
}

TEST(Lambdas, CaptureByValueIsASnapshot) {
  int limit = 2;
  auto below = [limit](int value) { return value < limit; };
  limit = 100;  // the lambda already copied the old value
  CHECK(below(1));
  CHECK(!below(50));
}

TEST(Lambdas, MutableCaptureKeepsStateInsideTheClosure) {
  auto counter = make_counter(5);
  CHECK_EQ(counter(), 5);
  CHECK_EQ(counter(), 6);
  CHECK_EQ(counter(), 7);

  const auto other = make_counter();  // independent state
  CHECK_EQ(other(), 0);
  CHECK_EQ(counter(), 8);
}

TEST(Lambdas, ClosuresOutliveTheirFactory) {
  std::function<int(int)> twice;
  {
    twice = make_multiplier(2);
  }  // no dangling: `factor` was copied into the closure
  CHECK_EQ(twice(21), 42);
  CHECK_EQ(make_multiplier(0)(123), 0);
  CHECK_EQ(make_multiplier(-3)(4), -12);
}

TEST(Lambdas, ApplyAllAcceptsAnyCallable) {
  CHECK_EQ(apply_all({1, 2, 3}, [](int x) { return x + 1; }), (std::vector<int>{2, 3, 4}));
  CHECK_EQ(apply_all({}, [](int x) { return x; }).size(), 0u);

  const std::vector<int> values = {1, 2, 3};
  const auto squares = apply_all(values, [](int x) { return x * x; });
  CHECK_EQ(squares, (std::vector<int>{1, 4, 9}));
  CHECK_EQ(values, (std::vector<int>{1, 2, 3}));  // input untouched
}

TEST(Lambdas, SortByLengthIsStable) {
  const std::vector<std::string> sorted = sort_by_length({"ccc", "a", "bb", "dd", "e"});
  CHECK_EQ(sorted, (std::vector<std::string>{"a", "e", "bb", "dd", "ccc"}));
  CHECK_EQ(sort_by_length({}).size(), 0u);
}

TEST(Lambdas, WordFrequencies) {
  const auto counts = word_frequencies({"b", "a", "b", "c", "b"});
  CHECK_EQ(counts.size(), 3u);
  CHECK_EQ(counts.at("b"), 3);
  CHECK_EQ(counts.at("a"), 1);
}

TEST(Lambdas, TopKOrderAndTiesAndLimit) {
  const auto counts = word_frequencies({"b", "a", "b", "c", "c", "a", "b"});
  const auto top = top_k(counts, 3);
  CHECK_EQ(top.size(), 3u);
  CHECK_EQ(top[0].first, "b");
  CHECK_EQ(top[0].second, 3);
  CHECK_EQ(top[1].first, "a");  // tie on 2 -> alphabetical
  CHECK_EQ(top[2].first, "c");

  CHECK_EQ(top_k(counts, 0).size(), 0u);
  CHECK_EQ(top_k(counts, 99).size(), 3u);
  CHECK_EQ(top_k({}, 3).size(), 0u);
}
