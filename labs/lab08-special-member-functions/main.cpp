#include <iostream>
#include <utility>
#include <vector>

#include "string.hpp"

int main() {
  using cs106l::String;

  const String greeting("hello");
  std::cout << "greeting      : " << greeting << " (" << greeting.size() << ")\n";

  String copy = greeting;
  copy[0] = 'H';
  std::cout << "copy          : " << copy << " (original still " << greeting << ")\n";

  String moved = std::move(copy);
  std::cout << "moved         : " << moved << "\n";
  std::cout << "moved-from    : \"" << copy << "\" (size " << copy.size() << ")\n";

  std::cout << "concat        : " << String("hello, ") + String("world") << '\n';
  std::cout << "compare       : " << (String("abc") < String("abd") ? "abc < abd" : "abc >= abd")
            << '\n';

  // Watch what a growing vector does to its elements.
  String::reset_stats();
  {
    std::vector<String> words;
    words.reserve(1);
    words.emplace_back("one");
    words.emplace_back("two");
    words.emplace_back("three");
    std::cout << "\nvector holds  :";
    for (const String& word : words) std::cout << ' ' << word;
    std::cout << "\nmoves         : " << String::move_count()
              << ", copies: " << String::copy_count() << '\n';
  }
  std::cout << "live strings  : " << String::live_instances() << '\n';
  return 0;
}
