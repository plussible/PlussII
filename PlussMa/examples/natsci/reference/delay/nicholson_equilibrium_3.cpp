#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // The rate vanishes at N* when the delayed density is N* as well.
  const double death = 0.3, production = 2.5, scale = 4.0;
  const double star = delay::nicholson_equilibrium(death, production, scale);
  const auto n = pluss::make_series({star});
  const auto rate = delay::nicholson_rate(n, n, death, production, scale).items<double>();
  std::cout << "N* = " << star << "  |rate| = " << std::abs(rate[0]) << "\n";
}
