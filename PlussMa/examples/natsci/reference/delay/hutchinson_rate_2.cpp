#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // The same population N = 5 against three delayed densities: a larger past density slows growth, and above K it reverses it.
  const auto n = pluss::make_series({5.0, 5.0, 5.0});
  const auto n_delayed = pluss::make_series({0.0, 10.0, 15.0});
  out.writeln("N_delayed =", n_delayed.items<double>());
  out.writeln("rate      =", delay::hutchinson_rate(n, n_delayed, 1.0, 10.0).items<double>());
}
