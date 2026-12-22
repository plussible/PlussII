#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  for (double s : {0.0, 0.5, 1.0})
    out.writeln("s =", s, " rate =", sg::stochastic_growth_rate(0.4, s));
}
