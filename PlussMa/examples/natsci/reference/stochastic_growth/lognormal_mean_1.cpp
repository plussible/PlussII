#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n0 = pluss::make_series({10.0});
  for (double t : {0.0, 1.0, 2.0, 5.0})
    out.writeln("t =", t, " mean =", sg::lognormal_mean(n0, 0.4, t).items<double>());
}
