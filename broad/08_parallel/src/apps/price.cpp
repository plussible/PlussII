// A parallel Monte Carlo price on every thread count: the answer must not change.   pluss run src/apps/price.cpp
#include <iostream>

#include "08_parallel/mc/montecarlo.h"

int main() {
  namespace tils = pluss::tils;
  double first = 0.0;
  for (std::int64_t threads : {1, 3, 8}) {
    tils::threads(threads);
    const double price = par::parallel_call_price(100, 105, 0.03, 0.2, 1.0, 48, 50000, 5);
    if (threads == 1) first = price;
    std::cout << threads << " threads: " << price << (price == first ? "  (same)" : "  (DIFFERENT)") << "\n";
  }
  std::cout << "exact " << par::call_price_exact(100, 105, 0.03, 0.2, 1.0) << "\n";
  return 0;
}
