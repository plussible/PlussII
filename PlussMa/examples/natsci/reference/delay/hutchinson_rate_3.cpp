#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // Series coefficients give every lane its own growth rate and carrying capacity.
  const auto n = pluss::make_series({1.0, 1.0, 1.0});
  const auto r = pluss::make_series({0.5, 1.0, 2.0});
  const auto k = pluss::make_series({4.0, 10.0, 100.0});
  out.writeln("r    =", r.items<double>());
  out.writeln("K    =", k.items<double>());
  out.writeln("rate =", delay::hutchinson_rate(n, n, r, k).items<double>());
}
