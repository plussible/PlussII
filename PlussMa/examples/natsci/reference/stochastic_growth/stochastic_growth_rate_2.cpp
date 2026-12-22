#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double r = 0.4, threshold = std::sqrt(2.0 * r);
  out.writeln("threshold s =", threshold);
  for (double s : {0.8, threshold, 1.0})
    out.writeln("s =", s, " rate =", sg::stochastic_growth_rate(r, s));
}
