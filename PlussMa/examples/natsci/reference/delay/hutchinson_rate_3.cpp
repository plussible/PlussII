#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(4);
  // Series coefficients give every lane its own growth rate and carrying capacity.
  const auto n = pluss::make_series({1.0, 1.0, 1.0});
  const auto n_delayed = pluss::make_series({1.0, 1.0, 1.0});
  const auto r = pluss::make_series({0.5, 1.0, 2.0});
  const auto k = pluss::make_series({4.0, 10.0, 100.0});
  const auto rate = delay::hutchinson_rate(n, n_delayed, r, k).items<double>();
  for (std::size_t i = 0; i < rate.size(); ++i)
    std::cout << "lane " << i << "  r = " << r.items<double>()[i] << "  K = " << k.items<double>()[i] << "  rate = " << rate[i] << "\n";
}
