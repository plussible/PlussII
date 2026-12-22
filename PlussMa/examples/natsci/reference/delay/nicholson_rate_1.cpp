#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // death 0.2, production 1.0, scale 1.0: the equilibrium is N* = ln 5, where births and deaths balance.
  const auto n = pluss::make_series({delay::nicholson_equilibrium(0.2, 1.0, 1.0)});
  out.writeln("N*           =", n.items<double>());
  out.writeln("|rate at N*| =", delay::nicholson_rate(n, n, 0.2, 1.0, 1.0).abs().items<double>());
}
