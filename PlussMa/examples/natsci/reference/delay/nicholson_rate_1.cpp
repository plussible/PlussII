#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // death 0.2, production 1.0, scale 1.0: the equilibrium is N* = ln(5), where birth and death balance and the rate is zero.
  const double star = delay::nicholson_equilibrium(0.2, 1.0, 1.0);
  const auto n = pluss::make_series({star});
  const auto rate = delay::nicholson_rate(n, n, 0.2, 1.0, 1.0).items<double>();
  std::cout << "N* = " << star << "  rate at N* = " << std::abs(rate[0]) << "\n";
}
