#include "safety.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <filesystem>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace cs106l {
namespace {

std::string lowercase(std::string_view text) {
  std::string result;
  result.reserve(text.size());
  for (const char ch : text) {
    result.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
  }
  return result;
}

}  // namespace

std::optional<LogLevel> parse_level(std::string_view text) {
  const std::string lowered = lowercase(text);
  if (lowered == "debug") return LogLevel::Debug;
  if (lowered == "info") return LogLevel::Info;
  if (lowered == "warning" || lowered == "warn") return LogLevel::Warning;
  if (lowered == "error") return LogLevel::Error;
  return std::nullopt;
}

std::string_view to_string(LogLevel level) {
  switch (level) {
    case LogLevel::Debug:
      return "DEBUG";
    case LogLevel::Info:
      return "INFO";
    case LogLevel::Warning:
      return "WARNING";
    case LogLevel::Error:
      return "ERROR";
  }
  return "UNKNOWN";
}

std::optional<int> to_int(std::string_view text) {
  if (text.empty()) return std::nullopt;

  int value = 0;
  const auto [ptr, error] = std::from_chars(text.data(), text.data() + text.size(), value);
  // from_chars stops at the first invalid character and does not skip leading
  // whitespace, so requiring ptr == end rejects "4x" and " 42".
  if (error != std::errc{} || ptr != text.data() + text.size()) return std::nullopt;
  return value;
}

std::optional<double> safe_divide(double numerator, double denominator) {
  if (denominator == 0.0) return std::nullopt;
  return numerator / denominator;
}

int get_or_default(const std::map<std::string, int>& values, const std::string& key,
                   int fallback) {
  const auto it = values.find(key);
  return it == values.end() ? fallback : it->second;
}

TempFile::TempFile(std::string path, std::string contents) : path_(std::move(path)) {
  std::ofstream out(path_, std::ios::binary | std::ios::trunc);
  if (out) out.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  if (!out) {
    // The object is not constructed yet, so the destructor will not run:
    // clean up here or a half-written file leaks.
    const std::string message = "TempFile: cannot create or write " + path_;
    out.close();
    remove_file();
    throw std::runtime_error(message);
  }
}

TempFile::~TempFile() { remove_file(); }

TempFile::TempFile(TempFile&& other) noexcept : path_(std::move(other.path_)) {
  other.path_.clear();  // the moved-from object must not delete our file
}

TempFile& TempFile::operator=(TempFile&& other) noexcept {
  if (this != &other) {
    remove_file();
    path_ = std::move(other.path_);
    other.path_.clear();
  }
  return *this;
}

bool TempFile::exists() const {
  if (path_.empty()) return false;
  std::error_code error;
  return std::filesystem::exists(path_, error) && !error;
}

void TempFile::remove_file() noexcept {
  if (path_.empty()) return;
  std::error_code error;  // destructor must not throw
  std::filesystem::remove(path_, error);
  path_.clear();
}

FileHandle::FileHandle(std::string path) : path_(std::move(path)), stream_(path_, std::ios::binary) {
  if (!stream_) throw std::runtime_error("FileHandle: cannot open " + path_);
}

std::string FileHandle::read_all() {
  return std::string(std::istreambuf_iterator<char>(stream_), std::istreambuf_iterator<char>());
}

const Directory* Directory::find(std::string_view name) const {
  for (const std::unique_ptr<Directory>& child : children_) {
    if (child->name_ == name) return child.get();
    if (const Directory* deeper = child->find(name)) return deeper;
  }
  return nullptr;
}

std::size_t Directory::size() const {
  std::size_t total = 1;
  for (const std::unique_ptr<Directory>& child : children_) total += child->size();
  return total;
}

std::shared_ptr<Node> make_chain(std::initializer_list<int> values) {
  std::shared_ptr<Node> head;
  // Build backwards so each node points at the already-built tail.
  for (auto it = values.end(); it != values.begin();) {
    --it;
    head = std::make_shared<Node>(Node{*it, std::move(head)});
  }
  return head;
}

std::size_t chain_length(const std::shared_ptr<Node>& head) {
  std::size_t length = 0;
  for (Node* current = head.get(); current != nullptr; current = current->next.get()) ++length;
  return length;
}

}  // namespace cs106l
