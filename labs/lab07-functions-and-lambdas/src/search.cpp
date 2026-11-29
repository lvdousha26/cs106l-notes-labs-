#include "search.hpp"

#include <algorithm>

namespace cs106l {

std::vector<std::string> filter_words(const std::vector<std::string>& words,
                                      const WordPredicate& predicate) {
  std::vector<std::string> result;
  std::copy_if(words.begin(), words.end(), std::back_inserter(result), predicate);
  return result;
}

std::vector<std::string> sort_by_length(std::vector<std::string> words) {
  // stable_sort keeps equal-length words in their original order, which makes
  // the output reproducible (std::sort would not).
  std::stable_sort(words.begin(), words.end(),
                   [](const std::string& a, const std::string& b) { return a.size() < b.size(); });
  return words;
}

std::map<std::string, int> word_frequencies(const std::vector<std::string>& words) {
  std::map<std::string, int> counts;
  for (const std::string& word : words) ++counts[word];
  return counts;
}

std::vector<std::pair<std::string, int>> top_k(const std::map<std::string, int>& counts,
                                               std::size_t k) {
  std::vector<std::pair<std::string, int>> ranked(counts.begin(), counts.end());

  const auto better = [](const auto& a, const auto& b) {
    if (a.second != b.second) return a.second > b.second;  // higher count first
    return a.first < b.first;                              // then alphabetical
  };

  // partial_sort is O(n log k): we only need the first k in order.
  const std::size_t keep = std::min(k, ranked.size());
  std::partial_sort(ranked.begin(), ranked.begin() + static_cast<std::ptrdiff_t>(keep),
                    ranked.end(), better);
  ranked.resize(keep);
  return ranked;
}

std::function<int(int)> make_multiplier(int factor) {
  // `factor` is captured by value (the default for a named variable is by
  // value too, but being explicit documents the lifetime reasoning).
  return [factor](int value) {
    return factor * value;
  };
}

std::function<int()> make_counter(int start) {
  // Init-capture creates a member initialised from `start`; `mutable` lets the
  // closure modify it, so each counter object has its own state.
  return [count = start]() mutable {
    return count++;
  };
}

}  // namespace cs106l
