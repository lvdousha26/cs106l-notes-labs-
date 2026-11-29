#include <algorithm>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

#include "range_algorithms.hpp"

int main(int argc, char** argv) {
  const std::string text = argc > 1 ? argv[1] : "3, -1, 4, -1, 5, 9, 2, 6, 5";

  std::vector<int> values;
  try {
    values = cs106l::parse_int_list(text);
  } catch (const std::exception& e) {
    std::cerr << "parse error: " << e.what() << '\n';
    return 1;
  }

  std::cout << "values:";
  for (int value : values) std::cout << ' ' << value;
  std::cout << "\ncount: " << values.size() << '\n';
  std::cout << "sum of squares: " << cs106l::sum_of_squares(values) << '\n';

  const std::vector<int> unique = cs106l::sorted_unique(values);
  std::cout << "sorted unique:";
  for (int value : unique) std::cout << ' ' << value;
  std::cout << "\nhas duplicate: " << (cs106l::has_duplicate(values) ? "yes" : "no") << '\n';

  const auto negatives = cs106l::indices_where(values, [](int value) { return value < 0; });
  std::cout << "negative at indices:";
  for (std::size_t index : negatives) std::cout << ' ' << index;
  std::cout << '\n';

  const auto evens = cs106l::collect_if(values.begin(), values.end(),
                                        [](int value) { return value % 2 == 0; });
  std::cout << "evens:";
  for (int value : evens) std::cout << ' ' << value;
  std::cout << '\n';

  // The custom range is just an iterator pair, so <numeric> accepts it.
  const cs106l::IntRange range(1, 11);
  std::cout << "sum 1..10 via IntRange: "
            << std::accumulate(range.begin(), range.end(), 0) << '\n';
  std::cout << "IntRange size: " << range.size() << '\n';
  return 0;
}
