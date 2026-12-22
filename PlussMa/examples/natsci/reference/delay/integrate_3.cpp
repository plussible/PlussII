#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(4);
  // Steps and refusal: steps_per_delay sets the RK4 step tau / steps; invalid settings throw pluss::Error.
  const auto rate = [](const pluss::Series &x, const pluss::Series &xd) { return xd.sub(x); };
  const auto history = [](double) { return pluss::make_series({1.0}); };
  const auto path = delay::integrate(rate, history, 0.5, 1.0, 10);
  std::cout << "step = " << path.times[1] << "  nodes = " << path.times.size() << "\n";
  try {
    delay::integrate(rate, history, -0.5, 1.0, 10);
  } catch (const pluss::Error &e) {
    std::cout << e.message() << "\n";
  }
  try {
    delay::integrate(rate, history, 0.5, 1.0, 1);
  } catch (const pluss::Error &e) {
    std::cout << e.message() << "\n";
  }
}
