#include "string.hpp"

#include <cstring>
#include <string_view>

namespace cs106l {

String::String(const char* text) {
  if (text == nullptr) return;  // nullptr is treated as the empty string
  size_ = std::strlen(text);
  data_ = new char[size_ + 1];
  std::memcpy(data_, text, size_ + 1);  // includes the '\0'
  ++live_;
}

String::String(std::size_t count, char ch) : size_(count) {
  data_ = new char[count + 1];
  std::memset(data_, ch, count);
  data_[count] = '\0';
  ++live_;
}

String::String(const String& other) : size_(other.size_) {
  if (other.size_ > 0) {
    data_ = new char[size_ + 1];
    std::memcpy(data_, other.data_, size_ + 1);
  }
  ++live_;
  ++copies_;
}

String::String(String&& other) noexcept : data_(other.data_), size_(other.size_) {
  // Leave the source in a valid, destructible state: no buffer, size zero.
  other.data_ = nullptr;
  other.size_ = 0;
  ++live_;
  ++moves_;
}

String& String::operator=(const String& other) {
  // Copy-and-swap: strong exception guarantee, and self-assignment works
  // because the copy is made before anything is released.
  String copy(other);
  swap(copy);
  return *this;
}

String& String::operator=(String&& other) noexcept {
  if (this != &other) {
    delete[] data_;
    data_ = other.data_;
    size_ = other.size_;
    other.data_ = nullptr;
    other.size_ = 0;
    ++moves_;
  }
  return *this;
}

String::~String() {
  delete[] data_;
  --live_;
}

String& String::operator+=(const String& other) {
  if (other.size_ == 0) return *this;

  const std::size_t new_size = size_ + other.size_;
  char* buffer = new char[new_size + 1];

  // Copy both halves *before* releasing the old buffer: `other` may alias
  // `*this` (s += s).
  if (size_ > 0) std::memcpy(buffer, data_, size_);
  std::memcpy(buffer + size_, other.data_, other.size_ + 1);

  delete[] data_;
  data_ = buffer;
  size_ = new_size;
  return *this;
}

void String::swap(String& other) noexcept {
  std::swap(data_, other.data_);
  std::swap(size_, other.size_);
}

bool operator==(const String& lhs, const String& rhs) {
  if (lhs.size_ != rhs.size_) return false;
  return std::memcmp(lhs.c_str(), rhs.c_str(), lhs.size_) == 0;
}

bool operator<(const String& lhs, const String& rhs) {
  return std::string_view(lhs.c_str(), lhs.size_) < std::string_view(rhs.c_str(), rhs.size_);
}

std::ostream& operator<<(std::ostream& os, const String& string) {
  return os.write(string.c_str(), static_cast<std::streamsize>(string.size()));
}

}  // namespace cs106l
