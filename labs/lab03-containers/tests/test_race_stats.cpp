#include "race_stats.hpp"

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "test_framework.hpp"

using cs106l::drivers_under;
using cs106l::parse_laps;
using cs106l::ranking;
using cs106l::summarize;

namespace {

std::vector<cs106l::Lap> laps_from(const std::string& text) {
  std::istringstream input(text);
  return parse_laps(input);
}

}  // namespace

TEST(Containers, ParseLapsSkipsCommentsAndBlankLines) {
  const auto laps = laps_from(
      "# driver time\n"
      "\n"
      "VER 91234\n"
      "HAM 91880 \r\n"
      "   # indented comment\n"
      "LEC 92100");
  CHECK_EQ(laps.size(), 3u);
  CHECK_EQ(laps[0].driver, "VER");
  CHECK_EQ(laps[0].lap_ms, 91234);
  CHECK_EQ(laps[2].driver, "LEC");
}

TEST(Containers, ParseLapsRejectsMalformedInput) {
  std::istringstream missing_time("VER\n");
  CHECK_THROWS(parse_laps(missing_time), std::invalid_argument);

  std::istringstream not_a_number("VER abc\n");
  CHECK_THROWS(parse_laps(not_a_number), std::invalid_argument);

  std::istringstream trailing_junk("VER 100 200\n");
  CHECK_THROWS(parse_laps(trailing_junk), std::invalid_argument);

  std::istringstream non_positive("VER 0\n");
  CHECK_THROWS(parse_laps(non_positive), std::invalid_argument);
}

TEST(Containers, SummarizeAccumulates) {
  const auto stats = summarize(laps_from("VER 100\nVER 90\nVER 120\nHAM 80\n"));
  CHECK_EQ(stats.size(), 2u);

  const auto& ver = stats.at("VER");
  CHECK_EQ(ver.laps, 3);
  CHECK_EQ(ver.total_ms, 310);
  CHECK_EQ(ver.best_ms, 90);
  CHECK_NEAR(ver.average_ms(), 310.0 / 3.0, 1e-9);

  const auto& ham = stats.at("HAM");
  CHECK_EQ(ham.laps, 1);
  CHECK_EQ(ham.best_ms, 80);
}

TEST(Containers, SummarizeOfEmptyInputIsEmpty) {
  CHECK(summarize({}).empty());
}

TEST(Containers, RankingIsByTotalThenName) {
  const auto stats = summarize(laps_from("B 100\nA 100\nC 50\nD 300\n"));
  const std::vector<std::string> order = ranking(stats, 10);
  CHECK_EQ(order.size(), 4u);
  CHECK_EQ(order[0], "C");
  CHECK_EQ(order[1], "A");  // tie on 100 -> alphabetical
  CHECK_EQ(order[2], "B");
  CHECK_EQ(order[3], "D");
}

TEST(Containers, RankingRespectsLimit) {
  const auto stats = summarize(laps_from("A 10\nB 20\nC 30\n"));
  CHECK_EQ(ranking(stats, 0).size(), 0u);
  CHECK_EQ(ranking(stats, 1).size(), 1u);
  CHECK_EQ(ranking(stats, 999).size(), 3u);
}

TEST(Containers, DriversUnderIsStrictAndAlphabetical) {
  const auto stats = summarize(laps_from("Z 200\nA 100\nM 150\n"));
  const std::vector<std::string> names = drivers_under(stats, 200);
  CHECK_EQ(names.size(), 2u);
  CHECK_EQ(names[0], "A");
  CHECK_EQ(names[1], "M");
}

TEST(Containers, StatsValueSemanticsWorkWithVector) {
  // DriverStats is an aggregate of ints: copying it into a vector is cheap and
  // cannot dangle. This is why we store stats by value rather than pointers.
  std::vector<cs106l::DriverStats> copies;
  copies.push_back(summarize(laps_from("A 1\n")).at("A"));
  copies.push_back(copies.front());
  CHECK_EQ(copies[1].total_ms, 1);
}
