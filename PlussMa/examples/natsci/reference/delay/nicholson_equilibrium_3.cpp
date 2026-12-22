#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // The rate vanishes at N* when the delayed density is N* as well.
  const double death = 0.3, production = 2.5, scale = 4.0;
  const auto n = pluss::make_series({delay::nicholson_equilibrium(death, production, scale)});
  out.writeln("N*      =", n.items<double>());
  out.writeln("|rate|  =", delay::nicholson_rate(n, n, death, production, scale).abs().items<double>());
}
