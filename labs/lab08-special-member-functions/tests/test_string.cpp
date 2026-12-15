#include "string.hpp"

#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "test_framework.hpp"

using cs106l::String;

TEST(StringBasics, Construction) {
  const String empty;
  CHECK(empty.empty());
  CHECK_EQ(empty.size(), 0u);
  CHECK_EQ(std::string(empty.c_str()), "");

  const String text("hello");
  CHECK_EQ(text.size(), 5u);
  CHECK_EQ(std::string(text.c_str()), "hello");

  const String repeated(3, 'x');
  CHECK_EQ(repeated.size(), 3u);
  CHECK_EQ(std::string(repeated.c_str()), "xxx");

  const String from_null(nullptr);
  CHECK(from_null.empty());
}

TEST(StringBasics, ElementAccessIsMutableOnlyWhenNonConst) {
  String text("abc");
  text[1] = 'X';
  const String& view = text;
  CHECK_EQ(view[1], 'X');
  static_assert(std::is_same_v<decltype(view[0]), const char&>);
  static_assert(std::is_same_v<decltype(text[0]), char&>);
}

TEST(StringCopy, CopyConstructorIsDeep) {
  String original("hello");
  String copy = original;
  copy[0] = 'H';

  CHECK_EQ(std::string(original.c_str()), "hello");
  CHECK_EQ(std::string(copy.c_str()), "Hello");
  CHECK(original == original);
  CHECK(original != copy);
  CHECK_EQ(original.size(), copy.size());
}

TEST(StringCopy, CopyAssignmentIsDeepAndSelfAssignmentIsSafe) {
  String a("hello");
  String b("bye");
  b = a;
  CHECK_EQ(std::string(b.c_str()), "hello");

  b[0] = 'H';
  CHECK_EQ(std::string(a.c_str()), "hello");

  // Go through a reference: `b = b` would trip clang's -Wself-assign-overloaded.
  String& alias = b;
  b = alias;  // self-assignment must not free the buffer it is about to copy
  CHECK_EQ(std::string(b.c_str()), "Hello");
}

TEST(StringMove, MoveConstructorStealsAndEmptiesTheSource) {
  String source("payload");
  const long long moves_before = String::move_count();

  String target = std::move(source);
  CHECK_EQ(std::string(target.c_str()), "payload");
  CHECK(source.empty());
  CHECK_EQ(source.size(), 0u);
  CHECK_EQ(std::string(source.c_str()), "");
  CHECK(String::move_count() > moves_before);

  source = String("reusable");  // moved-from objects must still be assignable
  CHECK_EQ(std::string(source.c_str()), "reusable");
}

TEST(StringMove, MoveAssignmentReleasesTheOldBuffer) {
  String a("first");
  String b("second");
  a = std::move(b);
  CHECK_EQ(std::string(a.c_str()), "second");
  CHECK(b.empty());

  // Self-move-assignment must not destroy the object.
  String c("keep");
  String& alias = c;  // go through a reference to avoid -Wself-move
  c = std::move(alias);
  CHECK_EQ(std::string(c.c_str()), "keep");
}

TEST(StringMove, VectorReallocationUsesMoveNotCopy) {
  // Because the move constructor is noexcept, std::vector is allowed to move
  // elements when it grows. If it were not noexcept, this test would see
  // copies instead (move_if_noexcept would pick the copy constructor).
  static_assert(std::is_nothrow_move_constructible_v<String>);
  static_assert(std::is_nothrow_move_assignable_v<String>);

  String::reset_stats();
  {
    std::vector<String> words;
    words.reserve(1);
    words.emplace_back("one");
    CHECK_EQ(String::copy_count(), 0);
    words.emplace_back("two");  // forces a reallocation
    CHECK_EQ(String::copy_count(), 0);
    CHECK(String::move_count() >= 1);
    CHECK_EQ(std::string(words[0].c_str()), "one");
    CHECK_EQ(std::string(words[1].c_str()), "two");
  }
}

TEST(StringOps, Concatenation) {
  const String a("hello");
  const String b(", world");

  String sum = a + b;
  CHECK_EQ(std::string(sum.c_str()), "hello, world");
  CHECK_EQ(std::string(a.c_str()), "hello");  // operands untouched

  sum += String("!");
  CHECK_EQ(std::string(sum.c_str()), "hello, world!");

  String self("ab");
  self += self;  // aliasing: must copy before releasing the old buffer
  CHECK_EQ(std::string(self.c_str()), "abab");

  String empty;
  empty += empty;
  CHECK(empty.empty());
}

TEST(StringOps, ComparisonAndStreaming) {
  CHECK(String("abc") == String("abc"));
  CHECK(String("abc") != String("abd"));
  CHECK(String("abc") < String("abd"));
  CHECK(String("ab") < String("abc"));  // shorter prefix is smaller
  CHECK(!(String("abc") < String("abc")));

  std::ostringstream os;
  os << String("a") << String("b") << String("c");
  CHECK_EQ(os.str(), "abc");

  std::ostringstream empty_stream;
  empty_stream << String();
  CHECK_EQ(empty_stream.str(), "");
}

TEST(StringOps, SwapIsNoexceptAndExchangesBuffers) {
  static_assert(noexcept(std::declval<String&>().swap(std::declval<String&>())));
  String a("left");
  String b("right");
  a.swap(b);
  CHECK_EQ(std::string(a.c_str()), "right");
  CHECK_EQ(std::string(b.c_str()), "left");
}

TEST(StringOps, LiveInstanceCounterBalances) {
  const long long before = String::live_instances();
  {
    String empty;
    String from_null(nullptr);
    CHECK_EQ(String::live_instances(), before + 2);
  }
  CHECK_EQ(String::live_instances(), before);
  {
    String a("a");
    String b = a;             // copy
    String c = std::move(b);  // move
    std::vector<String> v;
    v.push_back(a);
    v.push_back(c);
    CHECK_EQ(String::live_instances(), before + 5);
  }
  CHECK_EQ(String::live_instances(), before);
}
