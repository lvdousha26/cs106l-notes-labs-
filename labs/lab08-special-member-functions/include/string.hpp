// Lab 08 — the Rule of Five, written twice: once by hand, once by the compiler.
//
// `String` owns a heap buffer, so the compiler-generated copy operations are
// wrong (two objects would delete the same pointer). The five special member
// functions are:
//
//   ~String()                          release the buffer
//   String(const String&)              deep copy          (Rule of Three)
//   String& operator=(const String&)   copy-and-swap
//   String(String&&) noexcept          steal the buffer   (Rule of Five)
//   String& operator=(String&&)        steal, release old
//
// `noexcept` on the move operations is not decoration: `std::vector` uses
// `move_if_noexcept`, so a throwing move constructor makes reallocation fall
// back to *copying* every element. The tests measure this.

#ifndef CS106L_LAB08_STRING_HPP_
#define CS106L_LAB08_STRING_HPP_

#include <cstddef>
#include <ostream>
#include <utility>

namespace cs106l {

class String {
 public:
  String() noexcept { ++live_; }

  // Not explicit: `String s = "hi";` is a natural conversion, and the
  // constructor allocates so it can throw std::bad_alloc.
  String(const char* text);

  explicit String(std::size_t count, char ch);

  String(const String& other);
  String(String&& other) noexcept;
  String& operator=(const String& other);
  String& operator=(String&& other) noexcept;
  ~String();

  const char* c_str() const noexcept { return data_ != nullptr ? data_ : ""; }
  std::size_t size() const noexcept { return size_; }
  bool empty() const noexcept { return size_ == 0; }

  char& operator[](std::size_t index) { return data_[index]; }
  const char& operator[](std::size_t index) const { return data_[index]; }

  String& operator+=(const String& other);
  void swap(String& other) noexcept;

  // Instrumentation: makes the difference between copy and move observable in
  // tests instead of something you have to take on faith.
  static long long live_instances() noexcept { return live_; }
  static long long copy_count() noexcept { return copies_; }
  static long long move_count() noexcept { return moves_; }
  static void reset_stats() noexcept {
    copies_ = 0;
    moves_ = 0;
  }

  friend bool operator==(const String& lhs, const String& rhs);
  friend bool operator<(const String& lhs, const String& rhs);
  friend String operator+(String lhs, const String& rhs) { return lhs += rhs; }
  friend std::ostream& operator<<(std::ostream& os, const String& string);

 private:
  char* data_ = nullptr;
  std::size_t size_ = 0;

  inline static long long live_ = 0;
  inline static long long copies_ = 0;
  inline static long long moves_ = 0;
};

}  // namespace cs106l

#endif  // CS106L_LAB08_STRING_HPP_
