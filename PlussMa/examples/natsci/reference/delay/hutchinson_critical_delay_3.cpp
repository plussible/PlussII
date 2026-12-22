#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(4);
  // Integrate N' = r N (1 - N(t - tau) / K) just below and just above the critical delay and compare the last swing around K.
  const double r = 1.0, k = 10.0;
  const double critical = delay::hutchinson_critical_delay(r);
  for (double factor : {0.8, 1.25}) {
    const double tau = factor * critical;
    const auto rate = [&](const pluss::Series &x, const pluss::Series &xd) { return delay::hutchinson_rate(x, xd, r, k); };
    const auto history = [&](double) { return pluss::make_series({8.0}); };
    const auto path = delay::integrate(rate, history, tau, 60.0, 100);
    double lo = 1e9, hi = -1e9;
    for (std::size_t i = path.states.size() * 4 / 5; i < path.states.size(); ++i) {
      const double v = path.states[i].items<double>()[0];
      lo = std::min(lo, v);
      hi = std::max(hi, v);
    }
    std::cout << "tau = " << factor << " tau*  late range of N: [" << lo << ", " << hi << "]\n";
  }
}
