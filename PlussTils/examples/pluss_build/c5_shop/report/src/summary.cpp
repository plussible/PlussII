#include <report/summary.h>

#include <pluss/tils.h>

namespace report {

void print_basket(const pluss::Series& prices, double rate) {
  const auto taxed = pricing::with_tax(prices, rate);
  pluss::tils::println("{} items, {} before tax, {} after", prices.numel(), prices.sum().item<double>(), taxed.sum().item<double>());
}

}  // namespace report
