#include "streams_lab.hpp"

#include <sstream>
#include <string>
#include <vector>

#include "test_framework.hpp"

using cs106l::count_levels;
using cs106l::count_words;
using cs106l::parse_log;
using cs106l::split;
using cs106l::tokenize;
using cs106l::trim;

TEST(Streams, TrimHandlesCrlfAndTabs) {
  CHECK_EQ(trim("  hello  "), "hello");
  CHECK_EQ(trim("\t\r\n hello \r\n"), "hello");
  CHECK_EQ(trim(""), "");
  CHECK_EQ(trim("   "), "");
  CHECK_EQ(trim("a b"), "a b");  // interior whitespace is untouched
}

TEST(Streams, SplitKeepsEmptyFields) {
  CHECK_EQ(split("a,b,c", ',').size(), 3u);
  CHECK_EQ(split("a,b,c", ',')[1], "b");
  CHECK_EQ(split("a,,b", ',').size(), 3u);
  CHECK_EQ(split("a,,b", ',')[1], "");
  CHECK_EQ(split("", ',').size(), 1u);
  CHECK_EQ(split("", ',')[0], "");
  CHECK_EQ(split(",", ',').size(), 2u);
}

TEST(Streams, TokenizeLowercasesAndDropsPunctuation) {
  const std::vector<std::string> tokens = tokenize("Hello, world! 42 -- C++");
  CHECK_EQ(tokens.size(), 4u);
  CHECK_EQ(tokens[0], "hello");
  CHECK_EQ(tokens[1], "world");
  CHECK_EQ(tokens[2], "42");
  CHECK_EQ(tokens[3], "c");
  CHECK_EQ(tokenize("...").size(), 0u);
}

TEST(Streams, ParseLogSkipsCommentsButCountsLines) {
  std::istringstream input(
      "# header\n"
      "\n"
      "INFO  boot ok\n"
      "WARN  disk 87% full\r\n"
      "ERROR\n"
      "INFO  done");
  const auto entries = parse_log(input);

  CHECK_EQ(entries.size(), 4u);

  CHECK_EQ(entries[0].line, 3);
  CHECK_EQ(entries[0].level, "INFO");
  CHECK_EQ(entries[0].message, "boot ok");

  CHECK_EQ(entries[1].line, 4);
  CHECK_EQ(entries[1].level, "WARN");
  CHECK_EQ(entries[1].message, "disk 87% full");  // '\r' must be gone

  CHECK_EQ(entries[2].line, 5);
  CHECK_EQ(entries[2].level, "ERROR");
  CHECK_EQ(entries[2].message, "");

  CHECK_EQ(entries[3].line, 6);  // last line without '\n' is still read
  CHECK_EQ(entries[3].message, "done");
}

TEST(Streams, ParseLogOnEmptyInputReturnsEmpty) {
  std::istringstream input("");
  CHECK(parse_log(input).empty());

  std::istringstream only_comments("\n# a\n   # b\n\n");
  CHECK(parse_log(only_comments).empty());
}

TEST(Streams, CountLevels) {
  std::istringstream input("INFO a\nINFO b\nWARN c\nERROR d\nERROR e\nERROR f\n");
  const auto counts = count_levels(parse_log(input));
  CHECK_EQ(counts.size(), 3u);
  CHECK_EQ(counts.at("INFO"), 2);
  CHECK_EQ(counts.at("WARN"), 1);
  CHECK_EQ(counts.at("ERROR"), 3);
}

TEST(Streams, CountWordsIsCaseInsensitive) {
  std::istringstream input("The the THE cat, cat! dog\n");
  const auto counts = count_words(input);
  CHECK_EQ(counts.size(), 3u);
  CHECK_EQ(counts.at("the"), 3);
  CHECK_EQ(counts.at("cat"), 2);
  CHECK_EQ(counts.at("dog"), 1);
}

TEST(Streams, CountWordsOnEmptyStream) {
  std::istringstream input;
  CHECK(count_words(input).empty());
}
