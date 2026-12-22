#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // Hutchinson delayed logistic below the critical delay settles at K = 10; a batch of two lanes starts at 2 and 15.
  const double r = 1.0, k = 10.0, tau = 1.0;
  const auto rate = [&](const pluss::Series &x, const pluss::Series &xd) { return delay::hutchinson_rate(x, xd, r, k); };
  const auto history = [](double) { return pluss::make_series({2.0, 15.0}); };
  const auto path = delay::integrate(rate, history, tau, 40.0, 40);
  for (double t : {0.0, 5.0, 10.0, 20.0, 40.0}) {
    const auto x = path.states[static_cast<std::size_t>(t / tau * 40.0)].items<double>();
    std::cout << "t = " << t << "  N = [" << x[0] << ", " << x[1] << "]\n";
  }
}
