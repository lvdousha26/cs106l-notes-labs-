// Lab 01 — types, structs, enums and value semantics.
//
// Design notes:
//   * `enum class` instead of a plain `enum`: the enumerators live inside the
//     enum's scope (no `Hearts` leaking into the global namespace) and they do
//     not implicitly convert to `int`, which kills a whole class of bugs.
//   * `Card` is a plain aggregate: two small trivially-copyable members. There
//     is no invariant to protect, so a `struct` with public data is the right
//     tool — encapsulation would buy us nothing here.
//   * `Hand` *does* have an invariant (its total is derived from its cards),
//     so it is a `class` with private state and const member functions.

#ifndef CS106L_LAB01_CARD_HPP_
#define CS106L_LAB01_CARD_HPP_

#include <cstddef>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace cs106l {

enum class Suit { Clubs, Diamonds, Hearts, Spades };

enum class Rank {
  Two = 2,
  Three,
  Four,
  Five,
  Six,
  Seven,
  Eight,
  Nine,
  Ten,
  Jack,
  Queen,
  King,
  Ace,
};

struct Card {
  Rank rank{};
  Suit suit{};

  // Value semantics are exactly what we want for a card, so ask the compiler
  // for them explicitly instead of writing them by hand.
  friend bool operator==(const Card&, const Card&) = default;
};

std::string_view to_string(Rank rank);
std::string_view to_string(Suit suit);

// Round-trippable short form: "AS" (ace of spades), "10H", "2C".
std::string to_string(const Card& card);

// Blackjack pip value: aces count 11 here; `Hand` decides when to demote them.
int rank_value(Rank rank) noexcept;

class Hand {
 public:
  void add(Card card);
  void clear() noexcept;

  std::size_t size() const noexcept { return cards_.size(); }
  bool empty() const noexcept { return cards_.empty(); }
  const Card& operator[](std::size_t index) const { return cards_.at(index); }
  const std::vector<Card>& cards() const noexcept { return cards_; }

  // Highest total that does not exceed 21; if every interpretation busts,
  // returns the smallest total instead (so callers can still report it).
  int best_total() const noexcept;
  bool is_bust() const noexcept { return best_total() > 21; }
  bool is_blackjack() const noexcept { return size() == 2 && best_total() == 21; }

 private:
  std::vector<Card> cards_;
};

// Accepts "<rank><suit>" with a case-insensitive suit letter, e.g. "AS", "10h",
// "KD". Returns std::nullopt for anything malformed — the caller decides
// whether that is an error, which is the whole point of std::optional.
std::optional<Card> parse_card(std::string_view text);

// Streaming a card uses the same short form as to_string, so `std::cout << card`
// and parse_card round-trip.
std::ostream& operator<<(std::ostream& os, const Card& card);

}  // namespace cs106l

#endif  // CS106L_LAB01_CARD_HPP_
