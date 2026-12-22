#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(4);
  // r = 1, K = 10: the growth rate of N(t) when the delayed density is N(t - tau).
  const auto n = pluss::make_series({2.0, 5.0, 10.0});
  const auto n_delayed = pluss::make_series({2.0, 5.0, 10.0});
  const auto rate = delay::hutchinson_rate(n, n_delayed, 1.0, 10.0).items<double>();
  for (std::size_t i = 0; i < rate.size(); ++i)
    std::cout << "N = N_delayed = " << n.items<double>()[i] << "  rate = " << rate[i] << "\n";
}
