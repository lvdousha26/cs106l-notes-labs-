// Lab 02 — streams: formatted vs. unformatted input, and the failure states.
//
// The two ways to read from a stream are not interchangeable:
//   * `operator>>` skips leading whitespace and stops at the first character
//     that does not fit the target type;
//   * `std::getline` reads everything up to a delimiter and *does not* strip a
//     trailing '\r', which is why Windows-authored files look "fine" in a
//     terminal and then fail string comparisons in tests.
//
// Both set failbit/eofbit on the stream. Checking those bits (or, better,
// using the stream in a boolean context) is the difference between a parser
// that works and one that silently drops the last line.

#ifndef CS106L_LAB02_STREAMS_HPP_
#define CS106L_LAB02_STREAMS_HPP_

#include <cstddef>
#include <istream>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace cs106l {

struct LogEntry {
  int line = 0;         // 1-based physical line number in the input
  std::string level;    // first whitespace-delimited field, e.g. "INFO"
  std::string message;  // the rest of the line, trimmed
};

// Removes leading/trailing whitespace (including '\r', so CRLF input works).
std::string trim(std::string_view text);

// Splits on every occurrence of `delim`. `split("", ',')` returns {""}, and
// "a,,b" returns {"a", "", "b"} — empty fields are preserved on purpose.
std::vector<std::string> split(std::string_view text, char delim);

// Splits on non-alphanumeric characters and lowercases the result, so
// "Hello, world!" -> {"hello", "world"}.
std::vector<std::string> tokenize(std::string_view line);

// Parses lines of the form "<LEVEL> <message>". Blank lines and lines whose
// first non-space character is '#' are skipped, but they still consume a line
// number. A line with only a level yields an empty message.
std::vector<LogEntry> parse_log(std::istream& input);

std::map<std::string, int> count_levels(const std::vector<LogEntry>& entries);

// Frequency table over the tokens of the whole stream. Ties are irrelevant
// because std::map keeps keys ordered.
std::map<std::string, int> count_words(std::istream& input);

}  // namespace cs106l

#endif  // CS106L_LAB02_STREAMS_HPP_
