#include "card.hpp"

#include <string>
#include <type_traits>

#include "test_framework.hpp"

using cs106l::Card;
using cs106l::Hand;
using cs106l::Rank;
using cs106l::Suit;

namespace {

Card make(Rank rank, Suit suit = Suit::Spades) { return Card{rank, suit}; }

}  // namespace

TEST(Types, EnumClassDoesNotConvertToInt) {
  static_assert(!std::is_convertible_v<Suit, int>,
                "enum class must not implicitly convert to int");
  static_assert(std::is_same_v<std::underlying_type_t<Rank>, int>);
  CHECK(true);
}

TEST(Types, RankValues) {
  CHECK_EQ(cs106l::rank_value(Rank::Two), 2);
  CHECK_EQ(cs106l::rank_value(Rank::Ten), 10);
  CHECK_EQ(cs106l::rank_value(Rank::Jack), 10);
  CHECK_EQ(cs106l::rank_value(Rank::Queen), 10);
  CHECK_EQ(cs106l::rank_value(Rank::King), 10);
  CHECK_EQ(cs106l::rank_value(Rank::Ace), 11);
}

TEST(Types, CardEqualityIsMemberwise) {
  CHECK(make(Rank::Ace, Suit::Spades) == make(Rank::Ace, Suit::Spades));
  CHECK_NE(make(Rank::Ace, Suit::Spades), make(Rank::Ace, Suit::Hearts));
}

TEST(Types, ToStringRoundTrips) {
  for (const std::string text : {"AS", "10H", "2C", "KD", "9d"}) {
    const auto card = cs106l::parse_card(text);
    CHECK(card.has_value());
    CHECK_EQ(cs106l::to_string(*card).substr(0, cs106l::to_string(*card).size() - 1),
             std::string(text.substr(0, text.size() - 1)));
  }
}

TEST(Types, ParseRejectsGarbage) {
  CHECK(!cs106l::parse_card("").has_value());
  CHECK(!cs106l::parse_card("A").has_value());
  CHECK(!cs106l::parse_card("AX").has_value());
  CHECK(!cs106l::parse_card("11S").has_value());
  CHECK(!cs106l::parse_card("ASD").has_value());
}

TEST(Hand, EmptyHandHasZeroTotal) {
  const Hand hand;
  CHECK(hand.empty());
  CHECK_EQ(hand.size(), 0u);
  CHECK_EQ(hand.best_total(), 0);
  CHECK(!hand.is_blackjack());
  CHECK(!hand.is_bust());
}

TEST(Hand, AceCountsElevenWhenItFits) {
  Hand hand;
  hand.add(make(Rank::Ace));
  hand.add(make(Rank::King));
  CHECK_EQ(hand.best_total(), 21);
  CHECK(hand.is_blackjack());
}

TEST(Hand, AceDemotesToAvoidBust) {
  Hand hand;
  hand.add(make(Rank::Ace));
  hand.add(make(Rank::Nine));
  hand.add(make(Rank::Five));  // 11 + 9 + 5 = 25 -> 1 + 9 + 5 = 15
  CHECK_EQ(hand.best_total(), 15);
  CHECK(!hand.is_bust());
}

TEST(Hand, MultipleAcesDemoteOneAtATime) {
  Hand hand;
  hand.add(make(Rank::Ace));
  hand.add(make(Rank::Ace));
  hand.add(make(Rank::Ace));
  CHECK_EQ(hand.best_total(), 13);  // 11 + 1 + 1

  hand.add(make(Rank::Nine));
  CHECK_EQ(hand.best_total(), 12);  // 1 + 1 + 1 + 9
}

TEST(Hand, BustReportsSmallestTotal) {
  Hand hand;
  hand.add(make(Rank::King));
  hand.add(make(Rank::Queen));
  hand.add(make(Rank::Two));
  CHECK_EQ(hand.best_total(), 22);
  CHECK(hand.is_bust());
}

TEST(Hand, ClearResetsEverything) {
  Hand hand;
  hand.add(make(Rank::Ace));
  hand.clear();
  CHECK(hand.empty());
  CHECK_EQ(hand.best_total(), 0);
}

TEST(Hand, ConstHandIsReadable) {
  Hand mutable_hand;
  mutable_hand.add(make(Rank::Five, Suit::Hearts));
  const Hand& hand = mutable_hand;
  CHECK_EQ(hand.size(), 1u);
  CHECK_EQ(hand.best_total(), 5);
  CHECK_EQ(cs106l::to_string(hand[0]), "5H");
}
