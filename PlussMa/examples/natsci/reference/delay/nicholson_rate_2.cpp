#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // Births depend on the delayed density only: with N = 1 fixed, a few delayed densities show the hump-shaped birth term P N_d exp(-N_d / N0).
  const auto n = pluss::make_series({1.0, 1.0, 1.0, 1.0});
  const auto n_delayed = pluss::make_series({0.0, 1.0, 2.0, 6.0});
  const auto rate = delay::nicholson_rate(n, n_delayed, 0.2, 1.0, 1.0).items<double>();
  const auto past = n_delayed.items<double>();
  for (std::size_t i = 0; i < rate.size(); ++i)
    std::cout << "N_delayed = " << past[i] << "  rate = " << rate[i] << "\n";
}
