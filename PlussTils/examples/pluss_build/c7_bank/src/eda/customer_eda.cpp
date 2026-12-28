#include <bank/data.h>
#include <bank/version.h>
#include <pluss/tils.h>

int main() {
  const auto balances = bank::balances();
  pluss::tils::println("{} {}: {} accounts, smallest {}, total {}", BANK_NAME, BANK_VERSION, balances.numel(), balances.min().item<double>(),
                       balances.sum().item<double>());
}
