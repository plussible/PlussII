#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // Per-lane coefficients: three lanes with different death rates, same production and scale, all at N = N_delayed = 1.
  const auto n = pluss::make_series({1.0, 1.0, 1.0});
  const auto death = pluss::make_series({0.1, 0.5, 1.0});
  const auto rate = delay::nicholson_rate(n, n, death, 2.0, 1.5).items<double>();
  for (std::size_t i = 0; i < rate.size(); ++i)
    std::cout << "death = " << death.items<double>()[i] << "  rate = " << rate[i] << "\n";
}
