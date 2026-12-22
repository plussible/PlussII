#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Per-lane coefficients: three death rates with the same production and scale, all at N = N_delayed = 1.
  const auto n = pluss::make_series({1.0, 1.0, 1.0});
  const auto death = pluss::make_series({0.1, 0.5, 1.0});
  out.writeln("death =", death.items<double>());
  out.writeln("rate  =", delay::nicholson_rate(n, n, death, 2.0, 1.5).items<double>());
}
