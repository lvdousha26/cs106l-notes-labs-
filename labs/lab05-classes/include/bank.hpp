// Lab 05 — classes, encapsulation, operators, and static members.
//
// Two different kinds of abstraction live here:
//
//   Money    a *value type*: immutable arithmetic, no invariants beyond the
//            representation, every operator is a free function or a friend so
//            that `2 * price` works as well as `price * 2`.
//   Account  an *entity*: identity (owner), mutable state (balance), and an
//            invariant that every public member function must preserve
//            (balance >= 0). The invariant is enforced in one place — the
//            withdraw/transfer functions — instead of trusting callers.

#ifndef CS106L_LAB05_BANK_HPP_
#define CS106L_LAB05_BANK_HPP_

#include <compare>
#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

namespace cs106l {

class Money {
 public:
  Money() = default;  // zero

  // `explicit`: `Money m = 500;` would silently mean "500 cents", which is a
  // units bug waiting to happen. Force the caller to spell out the unit.
  explicit constexpr Money(long long cents) : cents_(cents) {}

  static constexpr Money from_yuan(long long yuan) { return Money(yuan * 100); }

  constexpr long long cents() const noexcept { return cents_; }
  constexpr double yuan() const noexcept { return static_cast<double>(cents_) / 100.0; }

  Money& operator+=(const Money& other) {
    cents_ += other.cents_;
    return *this;
  }
  Money& operator-=(const Money& other) {
    cents_ -= other.cents_;
    return *this;
  }
  Money& operator*=(int factor) {
    cents_ *= factor;
    return *this;
  }
  constexpr Money operator-() const { return Money(-cents_); }

  std::string to_string() const;

  // Defaulted comparisons: memberwise, so `==` compares cents_ and `<=>`
  // gives a total order. Writing them by hand would be six chances to typo.
  friend bool operator==(const Money&, const Money&) = default;
  friend std::strong_ordering operator<=>(const Money&, const Money&) = default;

  // Compound assignment above + these free operators = `a + b` without making
  // the class a friend of anything, and without duplicating the arithmetic.
  friend Money operator+(Money lhs, const Money& rhs) { return lhs += rhs; }
  friend Money operator-(Money lhs, const Money& rhs) { return lhs -= rhs; }
  friend Money operator*(Money lhs, int factor) { return lhs *= factor; }
  friend Money operator*(int factor, Money rhs) { return rhs *= factor; }

  friend std::ostream& operator<<(std::ostream& os, const Money& money) {
    return os << money.to_string();
  }

 private:
  long long cents_ = 0;
};

class Account {
 public:
  explicit Account(std::string owner, Money opening_balance = Money{});

  Account(const Account& other);
  Account& operator=(const Account& other);
  Account(Account&&) noexcept = default;
  Account& operator=(Account&&) noexcept = default;
  ~Account();

  const std::string& owner() const noexcept { return owner_; }
  Money balance() const noexcept { return balance_; }
  const std::vector<Money>& history() const noexcept { return history_; }

  // Both throw std::invalid_argument for non-positive amounts;
  // withdraw also throws std::domain_error when funds are insufficient.
  void deposit(Money amount);
  void withdraw(Money amount);
  void transfer_to(Account& other, Money amount);

  // Static members belong to the class, not to an instance. Defined inline so
  // there is exactly one object across all translation units (C++17).
  static int live_accounts() noexcept { return live_count_; }

 private:
  std::string owner_;
  Money balance_;
  std::vector<Money> history_;

  inline static int live_count_ = 0;
};

}  // namespace cs106l

#endif  // CS106L_LAB05_BANK_HPP_
