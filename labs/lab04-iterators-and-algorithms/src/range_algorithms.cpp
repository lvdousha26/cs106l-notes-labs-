#include "range_algorithms.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <numeric>
#include <system_error>

namespace cs106l {
namespace {

bool is_separator(char ch) {
  return ch == ',' || std::isspace(static_cast<unsigned char>(ch)) != 0;
}

}  // namespace

std::vector<int> parse_int_list(std::string_view text) {
  std::vector<int> values;
  std::size_t i = 0;

  while (i < text.size()) {
    while (i < text.size() && is_separator(text[i])) ++i;
    if (i == text.size()) break;

    const char* const begin = text.data() + i;
    const char* const end = text.data() + text.size();

    int value = 0;
    const auto [ptr, error] = std::from_chars(begin, end, value);
    if (error != std::errc{}) {
      throw std::invalid_argument("not an integer near: " + std::string(text.substr(i)));
    }
    values.push_back(value);
    i = static_cast<std::size_t>(ptr - text.data());

    if (i < text.size() && !is_separator(text[i])) {
      throw std::invalid_argument("unexpected character '" + std::string(1, text[i]) +
                                  "' after a number");
    }
  }

  return values;
}

std::vector<int> read_ints(std::istream& input) {
  std::vector<int> values;
  std::istream_iterator<int> it(input);
  const std::istream_iterator<int> end;
  std::copy(it, end, std::back_inserter(values));
  return values;
}

int sum_of_squares(const std::vector<int>& values) {
  return std::accumulate(values.begin(), values.end(), 0,
                         [](int sum, int value) { return sum + value * value; });
}

std::vector<int> sorted_unique(std::vector<int> values) {
  std::sort(values.begin(), values.end());
  const auto new_end = std::unique(values.begin(), values.end());
  values.erase(new_end, values.end());  // unique only moves elements; erase shrinks
  return values;
}

bool has_duplicate(const std::vector<int>& values) {
  if (values.size() < 2) return false;
  std::vector<int> copy = values;
  std::sort(copy.begin(), copy.end());
  return std::adjacent_find(copy.begin(), copy.end()) != copy.end();
}

}  // namespace cs106l
