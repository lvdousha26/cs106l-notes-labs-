#include "card.hpp"

#include <cctype>
#include <stdexcept>

namespace cs106l {
namespace {

char suit_letter(Suit suit) {
  switch (suit) {
    case Suit::Clubs:
      return 'C';
    case Suit::Diamonds:
      return 'D';
    case Suit::Hearts:
      return 'H';
    case Suit::Spades:
      return 'S';
  }
  return '?';
}

std::optional<Suit> suit_from_letter(char letter) {
  switch (static_cast<char>(std::toupper(static_cast<unsigned char>(letter)))) {
    case 'C':
      return Suit::Clubs;
    case 'D':
      return Suit::Diamonds;
    case 'H':
      return Suit::Hearts;
    case 'S':
      return Suit::Spades;
    default:
      return std::nullopt;
  }
}

std::optional<Rank> rank_from_text(std::string_view text) {
  if (text == "2") return Rank::Two;
  if (text == "3") return Rank::Three;
  if (text == "4") return Rank::Four;
  if (text == "5") return Rank::Five;
  if (text == "6") return Rank::Six;
  if (text == "7") return Rank::Seven;
  if (text == "8") return Rank::Eight;
  if (text == "9") return Rank::Nine;
  if (text == "10") return Rank::Ten;
  if (text == "J" || text == "j") return Rank::Jack;
  if (text == "Q" || text == "q") return Rank::Queen;
  if (text == "K" || text == "k") return Rank::King;
  if (text == "A" || text == "a") return Rank::Ace;
  return std::nullopt;
}

}  // namespace

std::string_view to_string(Rank rank) {
  switch (rank) {
    case Rank::Two:
      return "2";
    case Rank::Three:
      return "3";
    case Rank::Four:
      return "4";
    case Rank::Five:
      return "5";
    case Rank::Six:
      return "6";
    case Rank::Seven:
      return "7";
    case Rank::Eight:
      return "8";
    case Rank::Nine:
      return "9";
    case Rank::Ten:
      return "10";
    case Rank::Jack:
      return "J";
    case Rank::Queen:
      return "Q";
    case Rank::King:
      return "K";
    case Rank::Ace:
      return "A";
  }
  return "?";
}

std::string_view to_string(Suit suit) {
  switch (suit) {
    case Suit::Clubs:
      return "Clubs";
    case Suit::Diamonds:
      return "Diamonds";
    case Suit::Hearts:
      return "Hearts";
    case Suit::Spades:
      return "Spades";
  }
  return "?";
}

std::string to_string(const Card& card) {
  std::string result(to_string(card.rank));
  result.push_back(suit_letter(card.suit));
  return result;
}

int rank_value(Rank rank) noexcept {
  switch (rank) {
    case Rank::Jack:
    case Rank::Queen:
    case Rank::King:
      return 10;
    case Rank::Ace:
      return 11;
    default:
      return static_cast<int>(rank);
  }
}

void Hand::add(Card card) {
  cards_.push_back(card);
}

void Hand::clear() noexcept {
  cards_.clear();
}

int Hand::best_total() const noexcept {
  int total = 0;
  int aces = 0;
  for (const Card& card : cards_) {
    if (card.rank == Rank::Ace) ++aces;
    total += rank_value(card.rank);
  }
  // Every ace counted as 11; demote as many as needed to stay <= 21.
  while (total > 21 && aces > 0) {
    total -= 10;
    --aces;
  }
  return total;
}

std::optional<Card> parse_card(std::string_view text) {
  if (text.size() < 2 || text.size() > 3) return std::nullopt;

  const char suit_char = text.back();
  const std::string_view rank_text = text.substr(0, text.size() - 1);

  const auto suit = suit_from_letter(suit_char);
  const auto rank = rank_from_text(rank_text);
  if (!suit || !rank) return std::nullopt;

  return Card{*rank, *suit};
}

std::ostream& operator<<(std::ostream& os, const Card& card) {
  return os << to_string(card);
}

}  // namespace cs106l
