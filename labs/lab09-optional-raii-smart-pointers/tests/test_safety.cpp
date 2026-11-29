#include "safety.hpp"

#include <filesystem>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "test_framework.hpp"

using cs106l::Directory;
using cs106l::FileHandle;
using cs106l::LogLevel;
using cs106l::Node;
using cs106l::TempFile;

TEST(Optional, ParseLevelIsCaseInsensitive) {
  CHECK(cs106l::parse_level("info").has_value());
  CHECK_EQ(*cs106l::parse_level("INFO"), LogLevel::Info);
  CHECK_EQ(*cs106l::parse_level("WaRn"), LogLevel::Warning);
  CHECK_EQ(*cs106l::parse_level("warn"), LogLevel::Warning);
  CHECK_EQ(*cs106l::parse_level("error"), LogLevel::Error);

  CHECK(!cs106l::parse_level("trace").has_value());
  CHECK(!cs106l::parse_level("").has_value());
}

TEST(Optional, LevelOrderingIsMeaningful) {
  const auto warning = cs106l::parse_level("warning").value();
  const auto info = cs106l::parse_level("info").value();
  CHECK(info < warning);
  CHECK(warning >= LogLevel::Info);
  CHECK_EQ(cs106l::to_string(LogLevel::Error), "ERROR");
}

TEST(Optional, EveryLevelHasAName) {
  CHECK_EQ(cs106l::to_string(LogLevel::Debug), "DEBUG");
  CHECK_EQ(cs106l::to_string(LogLevel::Info), "INFO");
  CHECK_EQ(cs106l::to_string(LogLevel::Warning), "WARNING");
  CHECK_EQ(cs106l::to_string(LogLevel::Error), "ERROR");
}

TEST(Optional, ToIntRequiresTheWholeString) {
  CHECK_EQ(cs106l::to_int("42").value(), 42);
  CHECK_EQ(cs106l::to_int("-7").value(), -7);
  CHECK_EQ(cs106l::to_int("0").value(), 0);

  CHECK(!cs106l::to_int("4x").has_value());
  CHECK(!cs106l::to_int("").has_value());
  CHECK(!cs106l::to_int(" 42").has_value());
  CHECK(!cs106l::to_int("42 ").has_value());
  CHECK(!cs106l::to_int("+42").has_value());
  CHECK(!cs106l::to_int("99999999999999999999").has_value());
}

TEST(Optional, SafeDivideReturnsNulloptOnZero) {
  CHECK_NEAR(cs106l::safe_divide(6.0, 3.0).value(), 2.0, 1e-12);
  CHECK_NEAR(cs106l::safe_divide(-1.0, 4.0).value(), -0.25, 1e-12);
  CHECK(!cs106l::safe_divide(1.0, 0.0).has_value());
  CHECK(!cs106l::safe_divide(0.0, -0.0).has_value());
  CHECK_EQ(cs106l::safe_divide(1.0, 0.0).value_or(99.0), 99.0);
}

TEST(Optional, GetOrDefault) {
  const std::map<std::string, int> settings = {{"width", 80}, {"height", 24}};
  CHECK_EQ(cs106l::get_or_default(settings, "width", 0), 80);
  CHECK_EQ(cs106l::get_or_default(settings, "depth", 7), 7);
}

TEST(Raii, TempFileCreatesAndRemoves) {
  const std::string path = "lab09_test_tempfile.txt";
  {
    const TempFile temp(path, "payload");
    CHECK(temp.exists());
    CHECK(std::filesystem::exists(path));

    FileHandle handle(path);
    CHECK(handle.is_open());
    CHECK_EQ(handle.read_all(), "payload");
  }
  CHECK(!std::filesystem::exists(path));
}

TEST(Raii, TempFileMoveTransfersOwnership) {
  const std::string path = "lab09_test_moved.txt";
  {
    TempFile original(path, "x");
    TempFile moved = std::move(original);
    CHECK(moved.exists());
    CHECK(!original.exists());
    CHECK(original.path().empty());
    CHECK(std::filesystem::exists(path));
  }
  CHECK(!std::filesystem::exists(path));

  // Move assignment removes the target's previous file first.
  const std::string first = "lab09_test_assign_a.txt";
  const std::string second = "lab09_test_assign_b.txt";
  {
    TempFile a(first, "a");
    TempFile b(second, "b");
    a = std::move(b);
    CHECK(!std::filesystem::exists(first));  // a's old file was cleaned up
    CHECK(std::filesystem::exists(second));
  }
  CHECK(!std::filesystem::exists(second));
}

TEST(Raii, TempFileThrowsWhenPathIsNotWritable) {
  CHECK_THROWS(TempFile("lab09_missing_dir/note.txt", "x"), std::runtime_error);
  CHECK(!std::filesystem::exists("lab09_missing_dir/note.txt"));
}

TEST(Raii, FileHandleThrowsForMissingFile) {
  CHECK_THROWS(FileHandle("lab09_does_not_exist_12345.txt"), std::runtime_error);
}

TEST(Raii, TempFileIsNotCopyable) {
  static_assert(!std::is_copy_constructible_v<TempFile>);
  static_assert(!std::is_copy_assignable_v<TempFile>);
  static_assert(std::is_nothrow_move_constructible_v<TempFile>);
}

TEST(Ownership, DirectoryTreeIsUniqueAndMoveOnly) {
  static_assert(!std::is_copy_constructible_v<Directory>);
  static_assert(std::is_move_constructible_v<Directory>);

  auto root = std::make_unique<Directory>("root");
  auto src = std::make_unique<Directory>("src");
  src->add(std::make_unique<Directory>("main.cpp"));
  src->add(std::make_unique<Directory>("util.cpp"));
  root->add(std::move(src));
  root->add(std::make_unique<Directory>("README.md"));

  CHECK_EQ(root->size(), 5u);
  CHECK_EQ(root->children().size(), 2u);

  const Directory* util = root->find("util.cpp");
  CHECK(util != nullptr);
  CHECK_EQ(util->name(), "util.cpp");
  CHECK(root->find("nope") == nullptr);
}

TEST(Ownership, DirectoryMoveKeepsTheTreeIntact) {
  Directory original("root");
  original.add(std::make_unique<Directory>("a"));
  Directory moved = std::move(original);
  CHECK_EQ(moved.name(), "root");
  CHECK_EQ(moved.size(), 2u);
  CHECK(moved.find("a") != nullptr);
}

TEST(Ownership, SharedChainSharesTheTail) {
  std::shared_ptr<Node> head = cs106l::make_chain({1, 2, 3});
  CHECK_EQ(cs106l::chain_length(head), 3u);
  CHECK_EQ(head->value, 1);
  CHECK_EQ(head->next->next->value, 3);
  CHECK(head->next->next->next == nullptr);
  CHECK_EQ(head.use_count(), 1);

  {
    std::shared_ptr<Node> alias = head;
    CHECK_EQ(head.use_count(), 2);
  }
  CHECK_EQ(head.use_count(), 1);

  {
    std::shared_ptr<Node> tail = head->next;  // a second owner of node 2
    CHECK_EQ(head->next.use_count(), 2);
    CHECK_EQ(tail->value, 2);
  }
  CHECK_EQ(head->next.use_count(), 1);

  CHECK(cs106l::make_chain({}) == nullptr);
  CHECK_EQ(cs106l::chain_length(nullptr), 0u);
}
