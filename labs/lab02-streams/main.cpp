#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "streams_lab.hpp"

namespace {

const char* kSampleLog =
    "# sample log — note the CRLF line ending on the WARN line\n"
    "INFO  boot ok\n"
    "\n"
    "WARN  disk 87% full\r\n"
    "ERROR write failed: disk full\n"
    "INFO  retry scheduled\n"
    "ERROR write failed: disk full\n";

const char* kSampleText =
    "the quick brown fox jumps over the lazy dog. "
    "The DOG sleeps; the fox runs!";

void print_top_words(const std::map<std::string, int>& counts, std::size_t k) {
  std::vector<std::pair<std::string, int>> ranked(counts.begin(), counts.end());
  std::sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) {
    if (a.second != b.second) return a.second > b.second;  // more frequent first
    return a.first < b.first;                              // readable tie-break
  });
  for (std::size_t i = 0; i < std::min(k, ranked.size()); ++i) {
    std::cout << "  " << ranked[i].first << " : " << ranked[i].second << '\n';
  }
}

}  // namespace

int main(int argc, char** argv) {
  // Two modes:
  //   lab02_demo            -> built-in sample log + sample text
  //   lab02_demo <file>     -> parse <file> as a log, then rank its words
  std::ifstream file;
  std::istringstream sample_log(kSampleLog);
  std::istringstream sample_text(kSampleText);

  std::istream* log_source = &sample_log;
  std::istream* word_source = &sample_text;

  if (argc > 1) {
    file.open(argv[1]);
    if (!file) {
      std::cerr << "cannot open " << argv[1] << '\n';
      return 1;
    }
    log_source = &file;
    word_source = &file;
  }

  const auto entries = cs106l::parse_log(*log_source);
  std::cout << "parsed " << entries.size() << " log entries\n";
  for (const auto& entry : entries) {
    std::cout << "  line " << entry.line << " [" << entry.level << "] " << entry.message << '\n';
  }

  std::cout << "\nlevels:\n";
  for (const auto& [level, count] : cs106l::count_levels(entries)) {
    std::cout << "  " << level << " : " << count << '\n';
  }

  std::cout << "\ntop words:\n";
  print_top_words(cs106l::count_words(*word_source), 5);
  return 0;
}
