#include <iostream>
#include <string>
#include <vector>

#include "card.hpp"

int main(int argc, char** argv) {
  std::vector<std::string> args(argv + 1, argv + argc);
  if (args.empty()) {
    args = {"AS", "KH"};  // a natural blackjack
  }

  cs106l::Hand hand;
  for (const std::string& text : args) {
    const auto card = cs106l::parse_card(text);
    if (!card) {
      std::cerr << "not a card: " << text << "  (expected e.g. AS, 10H, 2c)\n";
      return 1;
    }
    hand.add(*card);
    std::cout << "drew " << cs106l::to_string(*card) << " (" << cs106l::to_string(card->suit)
              << ")\n";
  }

  std::cout << "hand: ";
  for (std::size_t i = 0; i < hand.size(); ++i) {
    std::cout << (i == 0 ? "" : " ") << cs106l::to_string(hand[i]);
  }
  std::cout << "\ntotal: " << hand.best_total();
  if (hand.is_blackjack()) std::cout << "  (blackjack!)";
  if (hand.is_bust()) std::cout << "  (bust)";
  std::cout << '\n';
  return 0;
}
