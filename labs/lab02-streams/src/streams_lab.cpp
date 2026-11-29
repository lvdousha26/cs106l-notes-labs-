#include "streams_lab.hpp"

#include <cctype>

namespace cs106l {
namespace {

bool is_space(char ch) {
  return std::isspace(static_cast<unsigned char>(ch)) != 0;
}

bool is_word_char(char ch) {
  return std::isalnum(static_cast<unsigned char>(ch)) != 0;
}

}  // namespace

std::string trim(std::string_view text) {
  std::size_t begin = 0;
  std::size_t end = text.size();
  while (begin < end && is_space(text[begin])) ++begin;
  while (end > begin && is_space(text[end - 1])) --end;
  return std::string(text.substr(begin, end - begin));
}

std::vector<std::string> split(std::string_view text, char delim) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (true) {
    const std::size_t pos = text.find(delim, start);
    if (pos == std::string_view::npos) {
      parts.emplace_back(text.substr(start));
      return parts;
    }
    parts.emplace_back(text.substr(start, pos - start));
    start = pos + 1;
  }
}

std::vector<std::string> tokenize(std::string_view line) {
  std::vector<std::string> tokens;
  std::string current;
  for (const char ch : line) {
    if (is_word_char(ch)) {
      current.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    } else if (!current.empty()) {
      tokens.push_back(current);
      current.clear();
    }
  }
  if (!current.empty()) tokens.push_back(current);
  return tokens;
}

std::vector<LogEntry> parse_log(std::istream& input) {
  std::vector<LogEntry> entries;
  std::string raw;
  int line_number = 0;

  // `getline` returns the stream, and the stream converts to bool: false once
  // failbit is set. This loop therefore stops on EOF *and* on I/O errors,
  // which `while (!input.eof())` would not.
  while (std::getline(input, raw)) {
    ++line_number;

    const std::string line = trim(raw);
    if (line.empty() || line.front() == '#') continue;

    LogEntry entry;
    entry.line = line_number;

    const std::size_t split_at = line.find_first_of(" \t");
    if (split_at == std::string::npos) {
      entry.level = line;
    } else {
      entry.level = line.substr(0, split_at);
      entry.message = trim(std::string_view(line).substr(split_at + 1));
    }
    entries.push_back(std::move(entry));
  }

  // Leave the stream in a clean state for callers that want to reuse it.
  input.clear();
  return entries;
}

std::map<std::string, int> count_levels(const std::vector<LogEntry>& entries) {
  std::map<std::string, int> counts;
  for (const LogEntry& entry : entries) {
    ++counts[entry.level];
  }
  return counts;
}

std::map<std::string, int> count_words(std::istream& input) {
  std::map<std::string, int> counts;
  std::string line;
  while (std::getline(input, line)) {
    for (const std::string& token : tokenize(line)) {
      ++counts[token];
    }
  }
  input.clear();
  return counts;
}

}  // namespace cs106l
