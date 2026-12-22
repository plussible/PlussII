#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Births depend on the delayed density only: with N = 1 fixed, the birth term P N_d exp(-N_d / N0) rises, peaks and falls.
  const auto n = pluss::make_series({1.0, 1.0, 1.0, 1.0});
  const auto n_delayed = pluss::make_series({0.0, 1.0, 2.0, 6.0});
  out.writeln("N_delayed =", n_delayed.items<double>());
  out.writeln("rate      =", delay::nicholson_rate(n, n_delayed, 0.2, 1.0, 1.0).items<double>());
}
