// Lab 09 — optional, RAII, and ownership.
//
// Three ideas, one theme: make invalid states unrepresentable and make
// cleanup automatic.
//
//   std::optional<T>   "a T, or nothing" without pointers or sentinel values
//   RAII               a resource is released by a destructor, so it is
//                      released on every exit path (return, throw, break)
//   unique_ptr         exactly one owner; moving transfers it
//   shared_ptr         shared ownership; the last owner destroys the object
//
// The `Directory` tree is the interesting case: unique_ptr makes the tree
// non-copyable, which is correct — a directory has identity, not value
// semantics, and cloning it silently would be a bug factory.

#ifndef CS106L_LAB09_SAFETY_HPP_
#define CS106L_LAB09_SAFETY_HPP_

#include <cstddef>
#include <fstream>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cs106l {

enum class LogLevel { Debug = 0, Info = 1, Warning = 2, Error = 3 };

// Case-insensitive; unknown text yields std::nullopt instead of a default.
std::optional<LogLevel> parse_level(std::string_view text);
std::string_view to_string(LogLevel level);

// The whole string must be a valid int: "42" -> 42, "4x"/""/" 42" -> nullopt.
std::optional<int> to_int(std::string_view text);

// Division is the classic partial function: undefined at denominator == 0.
std::optional<double> safe_divide(double numerator, double denominator);

// Missing key is normal, not exceptional.
int get_or_default(const std::map<std::string, int>& values, const std::string& key,
                   int fallback);

// Owns a file on disk: created in the constructor, removed in the destructor.
class TempFile {
 public:
  TempFile(std::string path, std::string contents);
  ~TempFile();

  TempFile(const TempFile&) = delete;
  TempFile& operator=(const TempFile&) = delete;
  TempFile(TempFile&& other) noexcept;
  TempFile& operator=(TempFile&& other) noexcept;

  const std::string& path() const noexcept { return path_; }
  bool exists() const;

 private:
  void remove_file() noexcept;

  std::string path_;
};

// Rule of Zero: the std::ifstream member closes the file in its destructor,
// so this class needs no destructor, no copy/move operations, nothing.
class FileHandle {
 public:
  explicit FileHandle(std::string path);

  const std::string& path() const noexcept { return path_; }
  bool is_open() const { return stream_.is_open(); }
  std::string read_all();

 private:
  std::string path_;
  std::ifstream stream_;
};

// A tree with exclusive ownership. Copy is implicitly deleted because
// vector<unique_ptr<...>> is move-only.
class Directory {
 public:
  explicit Directory(std::string name) : name_(std::move(name)) {}

  // A directory has identity, not value semantics: cloning it silently is
  // almost always a bug, so copying is deleted explicitly. (Relying on the
  // implicitly-deleted copy constructor would also work, but then
  // std::is_copy_constructible reports true because std::vector's copy
  // constructor is declared even when its instantiation would fail.)
  Directory(const Directory&) = delete;
  Directory& operator=(const Directory&) = delete;
  Directory(Directory&&) noexcept = default;
  Directory& operator=(Directory&&) noexcept = default;
  ~Directory() = default;

  Directory& add(std::unique_ptr<Directory> child) {
    children_.push_back(std::move(child));
    return *this;
  }

  // Observer pointer: the caller may look, not take ownership.
  const Directory* find(std::string_view name) const;

  std::size_t size() const;  // number of nodes in this subtree, including self

  const std::string& name() const noexcept { return name_; }
  const std::vector<std::unique_ptr<Directory>>& children() const noexcept { return children_; }

 private:
  std::string name_;
  std::vector<std::unique_ptr<Directory>> children_;
};

// Shared ownership: a singly linked chain where several handles may refer to
// the same tail.
struct Node {
  int value = 0;
  std::shared_ptr<Node> next;
};

std::shared_ptr<Node> make_chain(std::initializer_list<int> values);
std::size_t chain_length(const std::shared_ptr<Node>& head);

}  // namespace cs106l

#endif  // CS106L_LAB09_SAFETY_HPP_
