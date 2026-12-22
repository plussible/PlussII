#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // tau* = pi / (2 r): the delay at which the equilibrium K of the delayed logistic loses stability.
  for (double r : {0.5, 1.0, 2.0})
    out.writeln("r =", r, " critical delay =", delay::hutchinson_critical_delay(r));
}
