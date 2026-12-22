#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n0 = pluss::make_series({1.0, 10.0, 100.0});
  out.writeln("n0   =", n0.items<double>());
  out.writeln("mean =", sg::lognormal_mean(n0, 0.4, 2.0).items<double>());
}
