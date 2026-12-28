#include <bank/data.h>
#include <pluss/tils.h>

int main() {
  const auto loans = bank::loans();
  const auto balances = bank::balances();
  pluss::tils::println("loans are {:.2f} times the balances", loans.sum().item<double>() / balances.sum().item<double>());
}
