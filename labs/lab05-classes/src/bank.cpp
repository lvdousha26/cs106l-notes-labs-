#include "bank.hpp"

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace cs106l {

std::string Money::to_string() const {
  const bool negative = cents_ < 0;
  // -LLONG_MIN overflows, so compute the magnitude in unsigned arithmetic.
  const unsigned long long magnitude = negative
                                           ? static_cast<unsigned long long>(-(cents_ + 1)) + 1ULL
                                           : static_cast<unsigned long long>(cents_);

  std::ostringstream os;
  if (negative) os << '-';
  os << "CNY " << magnitude / 100 << '.' << std::setfill('0') << std::setw(2) << magnitude % 100;
  return os.str();
}

Account::Account(std::string owner, Money opening_balance)
    : owner_(std::move(owner)), balance_(opening_balance) {
  if (balance_.cents() < 0) {
    throw std::invalid_argument("opening balance cannot be negative");
  }
  if (balance_.cents() > 0) history_.push_back(balance_);
  ++live_count_;
}

Account::Account(const Account& other)
    : owner_(other.owner_), balance_(other.balance_), history_(other.history_) {
  ++live_count_;
}

Account& Account::operator=(const Account& other) {
  // Self-assignment would otherwise wipe the state before copying it.
  if (this != &other) {
    owner_ = other.owner_;
    balance_ = other.balance_;
    history_ = other.history_;
  }
  return *this;
}

Account::~Account() {
  --live_count_;
}

void Account::deposit(Money amount) {
  if (amount.cents() <= 0) {
    throw std::invalid_argument("deposit amount must be positive");
  }
  balance_ += amount;
  history_.push_back(amount);
}

void Account::withdraw(Money amount) {
  if (amount.cents() <= 0) {
    throw std::invalid_argument("withdraw amount must be positive");
  }
  if (amount > balance_) {
    throw std::domain_error("insufficient funds: balance " + balance_.to_string() + ", requested " +
                            amount.to_string());
  }
  balance_ -= amount;
  history_.push_back(-amount);
}

void Account::transfer_to(Account& other, Money amount) {
  if (&other == this) {
    throw std::invalid_argument("cannot transfer to the same account");
  }
  withdraw(amount);  // may throw: no state has been touched yet
  other.deposit(amount);
}

}  // namespace cs106l
