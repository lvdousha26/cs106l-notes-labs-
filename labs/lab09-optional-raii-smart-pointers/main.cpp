#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "safety.hpp"

int main() {
  // 1. optional: unknown input is a value, not an error code.
  std::cout << "log levels:\n";
  for (const std::string text : {"info", "WARN", "Error", "trace"}) {
    const auto level = cs106l::parse_level(text);
    std::cout << "  " << text << " -> "
              << (level ? std::string(cs106l::to_string(*level)) : std::string("(unknown)"))
              << '\n';
  }

  std::cout << "to_int(\"42\")   = " << cs106l::to_int("42").value_or(-1) << '\n';
  std::cout << "to_int(\" 42\")  = " << cs106l::to_int(" 42").value_or(-1) << " (rejected)\n";
  std::cout << "1/0             = " << cs106l::safe_divide(1.0, 0.0).value_or(-1.0)
            << " (nullopt)\n";

  // 2. RAII: the file disappears when `temp` goes out of scope, on every path.
  {
    const cs106l::TempFile temp("lab09_demo_note.txt", "hello from RAII\n");
    {
      cs106l::FileHandle file(temp.path());
      std::cout << "\nfile contents  : " << file.read_all();
    }
    std::cout << "exists in scope : " << (temp.exists() ? "yes" : "no") << '\n';
  }
  {
    std::error_code ignored;
    const bool still_there = std::filesystem::exists("lab09_demo_note.txt", ignored);
    std::cout << "exists after    : " << (still_there ? "yes" : "no") << '\n';
  }

  // 3. unique_ptr: exclusive ownership makes the tree move-only.
  auto root = std::make_unique<cs106l::Directory>("root");
  auto src = std::make_unique<cs106l::Directory>("src");
  src->add(std::make_unique<cs106l::Directory>("main.cpp"));
  src->add(std::make_unique<cs106l::Directory>("util.cpp"));
  root->add(std::move(src));
  root->add(std::make_unique<cs106l::Directory>("README.md"));

  std::cout << "\ntree size       : " << root->size() << " nodes\n";
  if (const cs106l::Directory* util = root->find("util.cpp")) {
    std::cout << "found           : " << util->name() << '\n';
  }

  // 4. shared_ptr: two handles, one tail.
  std::shared_ptr<cs106l::Node> chain = cs106l::make_chain({1, 2, 3});
  std::shared_ptr<cs106l::Node> alias = chain;
  std::cout << "chain           :";
  for (cs106l::Node* node = chain.get(); node != nullptr; node = node->next.get()) {
    std::cout << ' ' << node->value;
  }
  std::cout << "\nlength          : " << cs106l::chain_length(chain)
            << ", head use_count: " << chain.use_count() << '\n';
  return 0;
}
