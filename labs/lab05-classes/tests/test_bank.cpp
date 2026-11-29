#include "bank.hpp"

#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "test_framework.hpp"

using cs106l::Account;
using cs106l::Money;

TEST(Money, ExplicitConstructorPreventsUnitConfusion) {
  static_assert(!std::is_convertible_v<long long, Money>,
                "Money must not be implicitly constructible from a raw integer");
  static_assert(std::is_trivially_copyable_v<Money>);
  CHECK_EQ(Money(500).cents(), 500);
  CHECK_EQ(Money::from_yuan(5).cents(), 500);
}

TEST(Money, Arithmetic) {
  const Money a = Money::from_yuan(10);
  const Money b = Money(250);

  CHECK_EQ((a + b).cents(), 1250);
  CHECK_EQ((a - b).cents(), 750);
  CHECK_EQ((b - a).cents(), -750);
  CHECK_EQ((-a).cents(), -1000);
  CHECK_EQ((a * 3).cents(), 3000);
  CHECK_EQ((3 * a).cents(), 3000);  // needs the int-first overload
  CHECK_EQ((a * 0).cents(), 0);
}

TEST(Money, CompoundAssignmentReturnsReference) {
  Money total;
  Money& ref = (total += Money::from_yuan(3));
  CHECK_EQ(&ref, &total);
  total -= Money(100);
  total *= 2;
  CHECK_EQ(total.cents(), 400);
}

TEST(Money, Comparisons) {
  const Money small = Money::from_yuan(1);
  const Money big = Money::from_yuan(2);
  CHECK(small < big);
  CHECK(big > small);
  CHECK(small <= small);
  CHECK(small == Money(100));
  CHECK(small != big);
}

TEST(Money, Formatting) {
  CHECK_EQ(Money(0).to_string(), "CNY 0.00");
  CHECK_EQ(Money(5).to_string(), "CNY 0.05");
  CHECK_EQ(Money(100).to_string(), "CNY 1.00");
  CHECK_EQ(Money(1234).to_string(), "CNY 12.34");
  CHECK_EQ(Money(-5).to_string(), "-CNY 0.05");
  CHECK_EQ(Money(-1234).to_string(), "-CNY 12.34");
}

TEST(Money, FormattingHandlesTheMinimumValue) {
  // -LLONG_MIN is not representable; a naive `-cents_` here is signed overflow (UB).
  const Money smallest(std::numeric_limits<long long>::min());
  CHECK_EQ(smallest.to_string(), "-CNY 92233720368547758.08");
}

TEST(Money, StreamOperatorMatchesToString) {
  std::ostringstream os;
  os << Money::from_yuan(7) << '|' << Money(-1);
  CHECK_EQ(os.str(), "CNY 7.00|-CNY 0.01");
}

TEST(Account, OpeningBalanceBecomesHistory) {
  const Account account("alice", Money::from_yuan(100));
  CHECK_EQ(account.owner(), "alice");
  CHECK_EQ(account.balance().cents(), 10000);
  CHECK_EQ(account.history().size(), 1u);
  CHECK_EQ(account.history()[0].cents(), 10000);
}

TEST(Account, RejectsNegativeOpeningBalance) {
  CHECK_THROWS(Account("bad", Money(-1)), std::invalid_argument);
}

TEST(Account, DepositAndWithdrawKeepInvariant) {
  Account account("alice");
  account.deposit(Money::from_yuan(100));
  account.withdraw(Money::from_yuan(40));
  CHECK_EQ(account.balance().cents(), 6000);
  CHECK_EQ(account.history().size(), 2u);
  CHECK_EQ(account.history()[1].cents(), -4000);  // withdrawals are negative

  CHECK_THROWS(account.deposit(Money(0)), std::invalid_argument);
  CHECK_THROWS(account.deposit(Money(-100)), std::invalid_argument);
  CHECK_THROWS(account.withdraw(Money(0)), std::invalid_argument);
  CHECK_THROWS(account.withdraw(Money::from_yuan(1000)), std::domain_error);

  CHECK_EQ(account.balance().cents(), 6000);  // failed calls changed nothing
}

TEST(Account, TransferMovesMoneyAndIsAtomic) {
  Account alice("alice", Money::from_yuan(100));
  Account bob("bob");

  alice.transfer_to(bob, Money::from_yuan(30));
  CHECK_EQ(alice.balance().cents(), 7000);
  CHECK_EQ(bob.balance().cents(), 3000);
  CHECK_EQ(bob.history().size(), 1u);

  CHECK_THROWS(alice.transfer_to(bob, Money::from_yuan(10000)), std::domain_error);
  CHECK_EQ(alice.balance().cents(), 7000);
  CHECK_EQ(bob.balance().cents(), 3000);

  CHECK_THROWS(alice.transfer_to(alice, Money::from_yuan(1)), std::invalid_argument);
}

TEST(Account, StaticCounterTracksLiveObjects) {
  const int base = Account::live_accounts();
  {
    Account a("a", Money::from_yuan(1));
    CHECK_EQ(Account::live_accounts(), base + 1);

    Account b = a;  // copy constructor also creates a live account
    CHECK_EQ(Account::live_accounts(), base + 2);
    CHECK_EQ(b.balance().cents(), 100);

    b.deposit(Money::from_yuan(1));
    CHECK_EQ(a.balance().cents(), 100);  // deep copy: independent balances

    Account c("c");
    c = a;  // assignment reuses an existing object, counter unchanged
    CHECK_EQ(Account::live_accounts(), base + 3);
    CHECK_EQ(c.owner(), "a");
  }
  CHECK_EQ(Account::live_accounts(), base);
}

TEST(Account, SelfAssignmentIsSafe) {
  Account account("alice", Money::from_yuan(10));
  Account& alias = account;
  account = alias;
  CHECK_EQ(account.owner(), "alice");
  CHECK_EQ(account.balance().cents(), 1000);
}

TEST(Account, ConstAccountIsReadable) {
  Account mutable_account("alice", Money::from_yuan(10));
  const Account& account = mutable_account;
  CHECK_EQ(account.balance().cents(), 1000);
  CHECK_EQ(account.history().size(), 1u);
  CHECK_EQ(account.owner(), "alice");
}
