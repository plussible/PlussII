#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // The scale multiplies the equilibrium; production at or below death gives zero or a negative value, i.e. no positive equilibrium and extinction.
  for (double production : {0.25, 0.5, 1.0, 4.0, 20.0})
    out.writeln("production =", production, " N* =", delay::nicholson_equilibrium(0.5, production, 3.0));
}
