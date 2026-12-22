#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(4);
  // The same population N = 5 with three different delayed densities: a larger past density slows growth, and above K it reverses it.
  const auto n = pluss::make_series({5.0, 5.0, 5.0});
  const auto n_delayed = pluss::make_series({0.0, 10.0, 15.0});
  const auto rate = delay::hutchinson_rate(n, n_delayed, 1.0, 10.0).items<double>();
  const auto past = n_delayed.items<double>();
  for (std::size_t i = 0; i < rate.size(); ++i)
    std::cout << "N_delayed = " << past[i] << "  rate = " << rate[i] << "\n";
}
