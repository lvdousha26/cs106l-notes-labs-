#include <iostream>
#include <string>

#include "bank.hpp"

int main() {
  using cs106l::Account;
  using cs106l::Money;

  const Money coffee = Money::from_yuan(18);
  const Money tea = Money(2500);  // 25.00 CNY, spelled in cents
  std::cout << "coffee: " << coffee << ", tea: " << tea << '\n';
  std::cout << "two coffees: " << coffee * 2 << ", with tea: " << coffee * 2 + tea << '\n';
  std::cout << "difference: " << tea - coffee << '\n';
  std::cout << "coffee < tea? " << (coffee < tea ? "yes" : "no") << '\n';

  Account alice("alice", Money::from_yuan(100));
  Account bob("bob");
  std::cout << "\n" << alice.owner() << ": " << alice.balance() << '\n';
  std::cout << bob.owner() << ": " << bob.balance() << '\n';

  alice.deposit(Money::from_yuan(50));
  alice.transfer_to(bob, Money::from_yuan(120));
  std::cout << "after transfer -> " << alice.owner() << ": " << alice.balance() << ", "
            << bob.owner() << ": " << bob.balance() << '\n';

  try {
    bob.withdraw(Money::from_yuan(1000));
  } catch (const std::domain_error& e) {
    std::cout << "rejected: " << e.what() << '\n';
  }

  std::cout << "history of " << bob.owner() << ":";
  for (const Money& entry : bob.history()) std::cout << ' ' << entry;
  std::cout << "\nlive accounts: " << Account::live_accounts() << '\n';
  return 0;
}
