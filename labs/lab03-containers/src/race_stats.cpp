#include "race_stats.hpp"

#include <algorithm>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace cs106l {
namespace {

bool is_blank_or_comment(const std::string& line) {
  const std::size_t first = line.find_first_not_of(" \t\r");
  return first == std::string::npos || line[first] == '#';
}

}  // namespace

std::vector<Lap> parse_laps(std::istream& input) {
  std::vector<Lap> laps;
  std::string line;
  int line_number = 0;

  while (std::getline(input, line)) {
    ++line_number;
    if (is_blank_or_comment(line)) continue;

    std::istringstream fields(line);
    Lap lap;
    if (!(fields >> lap.driver >> lap.lap_ms)) {
      throw std::invalid_argument("malformed lap on line " + std::to_string(line_number) + ": " +
                                  line);
    }
    if (lap.lap_ms <= 0) {
      throw std::invalid_argument("lap time must be positive on line " +
                                  std::to_string(line_number));
    }
    std::string extra;
    if (fields >> extra) {
      throw std::invalid_argument("trailing junk on line " + std::to_string(line_number) + ": " +
                                  extra);
    }
    laps.push_back(std::move(lap));
  }

  input.clear();
  return laps;
}

std::map<std::string, DriverStats> summarize(const std::vector<Lap>& laps) {
  std::map<std::string, DriverStats> stats;
  for (const Lap& lap : laps) {
    // operator[] default-constructs the entry when the key is new: no
    // `find`/`insert` dance needed for the accumulator pattern.
    DriverStats& entry = stats[lap.driver];
    ++entry.laps;
    entry.total_ms += lap.lap_ms;
    if (entry.best_ms == 0 || lap.lap_ms < entry.best_ms) {
      entry.best_ms = lap.lap_ms;
    }
  }
  return stats;
}

std::vector<std::string> ranking(const std::map<std::string, DriverStats>& stats,
                                 std::size_t limit) {
  // A set of (total, name) keeps itself sorted: insertion is O(log n) and
  // iteration is already in leaderboard order.
  std::set<std::pair<int, std::string>> ordered;
  for (const auto& [driver, entry] : stats) {
    ordered.emplace(entry.total_ms, driver);
  }

  std::vector<std::string> names;
  names.reserve(std::min(limit, ordered.size()));
  for (const auto& [total, driver] : ordered) {
    if (names.size() == limit) break;
    names.push_back(driver);
  }
  return names;
}

std::vector<std::string> drivers_under(const std::map<std::string, DriverStats>& stats,
                                       int threshold_ms) {
  std::vector<std::string> names;
  for (const auto& [driver, entry] : stats) {  // map iteration is name-ordered
    if (entry.total_ms < threshold_ms) names.push_back(driver);
  }
  return names;
}

}  // namespace cs106l
