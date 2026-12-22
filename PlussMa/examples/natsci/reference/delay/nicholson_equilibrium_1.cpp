#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // N* = scale * ln(production / death): production 2, death 0.5, scale 1 gives ln 4.
  out.writeln("N* =", delay::nicholson_equilibrium(0.5, 2.0, 1.0), " ln 4 =", std::log(4.0));
}
