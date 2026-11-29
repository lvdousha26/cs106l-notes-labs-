// Lab 03 — picking the right container.
//
// The interesting part of this lab is not the arithmetic, it is the choice:
//
//   std::vector<Lap>                 append-only input, best locality
//   std::map<string, DriverStats>    keyed lookup + deterministic iteration
//   std::set<pair<int,string>>       a self-sorting "leaderboard" index
//   std::unordered_map               same idea, different trade-off (see README)
//
// When you need "sorted by value" there is no standard container that does it
// for you: you either build an index (this lab) or sort a vector at the end
// (the demo). Both are O(n log n); the index wins when you re-query often.

#ifndef CS106L_LAB03_RACE_STATS_HPP_
#define CS106L_LAB03_RACE_STATS_HPP_

#include <cstddef>
#include <istream>
#include <map>
#include <string>
#include <vector>

namespace cs106l {

struct Lap {
  std::string driver;
  int lap_ms = 0;
};

struct DriverStats {
  int laps = 0;
  int total_ms = 0;
  int best_ms = 0;  // 0 until the first lap is recorded

  double average_ms() const {
    return laps == 0 ? 0.0 : static_cast<double>(total_ms) / static_cast<double>(laps);
  }
};

// Reads lines of the form "<driver> <milliseconds>".
// Blank lines and '#' comments are skipped. A malformed line throws
// std::invalid_argument whose message includes the 1-based line number.
std::vector<Lap> parse_laps(std::istream& input);

// Accumulates per-driver totals. Insertion order does not matter; the map's
// ordering by driver name makes the output deterministic.
std::map<std::string, DriverStats> summarize(const std::vector<Lap>& laps);

// Leaderboard: ascending by total time, ties broken by driver name.
// Returns at most `limit` names.
std::vector<std::string> ranking(const std::map<std::string, DriverStats>& stats,
                                 std::size_t limit);

// Drivers whose total time is strictly below `threshold_ms`, in name order.
std::vector<std::string> drivers_under(const std::map<std::string, DriverStats>& stats,
                                       int threshold_ms);

}  // namespace cs106l

#endif  // CS106L_LAB03_RACE_STATS_HPP_
