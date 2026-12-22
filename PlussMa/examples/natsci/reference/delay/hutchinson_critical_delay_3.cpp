#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // Integrate N' = r N (1 - N(t - tau) / K) just below and just above the critical delay and compare the late range of N.
  const double r = 1.0, k = 10.0;
  const double critical = delay::hutchinson_critical_delay(r);
  for (double factor : {0.8, 1.25}) {
    const auto rate = [&](const pluss::Series &x, const pluss::Series &xd) { return delay::hutchinson_rate(x, xd, r, k); };
    const auto history = [&](double) { return pluss::make_series({8.0}); };
    const auto path = delay::integrate(rate, history, factor * critical, 60.0, 100);
    const auto late = pluss::series::pile(std::vector<pluss::Series>(path.states.end() - 100, path.states.end()), 0);
    out.writeln("tau =", factor, "tau*  late range of N: [", late.amin().item<double>(), ",", late.amax().item<double>(), "]");
  }
}
