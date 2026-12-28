#include <bank/data.h>
#include <bank/version.h>
#include <pluss/tils.h>

int main() {
  const auto loans = bank::loans();
  pluss::tils::println("{} {}: {} loans, largest {}, mean {}", BANK_NAME, BANK_VERSION, loans.numel(), loans.max().item<double>(),
                       loans.mean().item<double>());
}
