#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(8);
  // x'(t) = -x(t - 1) with history x = 1 has the exact solution x(1) = 0 and x(2) = -1/2 (method of steps).
  const auto rate = [](const pluss::Series &, const pluss::Series &delayed) { return delayed.neg(); };
  const auto history = [](double) { return pluss::make_series({1.0}); };
  const auto path = delay::integrate(rate, history, 1.0, 2.0, 50);
  std::cout << "nodes = " << path.times.size() << "\n";
  std::cout << "x(1) = " << path.states[50].items<double>()[0] + 0.0 << "  exact 0\n";
  std::cout << "x(2) = " << path.states[100].items<double>()[0] << "  exact -0.5\n";
}
