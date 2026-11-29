#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "race_stats.hpp"

namespace {

const char* kSample =
    "# driver  lap time (ms)\n"
    "VER 91234\n"
    "HAM 91880\n"
    "VER 90999\n"
    "LEC 92100\n"
    "HAM 91500\n"
    "VER 91500\n";

}  // namespace

int main() {
  std::istringstream input(kSample);
  const auto laps = cs106l::parse_laps(input);
  const auto stats = cs106l::summarize(laps);

  // Present the table sorted by total time: copy into a vector, then sort.
  // O(n log n) once, versus maintaining a set index (see ranking()).
  std::vector<std::pair<std::string, cs106l::DriverStats>> rows(stats.begin(), stats.end());
  std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) {
    if (a.second.total_ms != b.second.total_ms) return a.second.total_ms < b.second.total_ms;
    return a.first < b.first;
  });

  std::cout << std::left << std::setw(6) << "pos" << std::setw(8) << "driver" << std::setw(8)
            << "laps" << std::setw(10) << "total" << std::setw(10) << "best"
            << "avg\n";
  int position = 1;
  for (const auto& [driver, entry] : rows) {
    std::cout << std::left << std::setw(6) << position++ << std::setw(8) << driver << std::setw(8)
              << entry.laps << std::setw(10) << entry.total_ms << std::setw(10) << entry.best_ms
              << static_cast<int>(entry.average_ms()) << '\n';
  }

  std::cout << "\ntop 2: ";
  for (const std::string& name : cs106l::ranking(stats, 2)) std::cout << name << ' ';
  std::cout << "\nunder 275s: ";
  for (const std::string& name : cs106l::drivers_under(stats, 275000)) std::cout << name << ' ';
  std::cout << '\n';
  return 0;
}
