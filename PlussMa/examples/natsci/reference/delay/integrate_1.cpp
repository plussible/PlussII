#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  // x'(t) = -x(t - 1) with history x = 1 has the exact solution x(1) = 0 and x(2) = -1/2 (method of steps).
  const auto rate = [](const pluss::Series &, const pluss::Series &delayed) { return delayed.neg(); };
  const auto history = [](double) { return pluss::make_series({1.0}); };
  const auto path = delay::integrate(rate, history, 1.0, 2.0, 50);
  out.writeln("nodes =", path.times.size());
  out.writeln("x(2)  =", path.states[100].items<double>(), " exact -0.5");
  out.print_defaults(PrintOptions{}.sci(3));
  out.writeln("x(1)  =", path.states[50].items<double>(), " exact 0");
}
