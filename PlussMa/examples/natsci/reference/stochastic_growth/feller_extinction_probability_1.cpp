#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({1.0, 2.0, 5.0, 10.0});
  out.writeln("n0    =", n0.items<double>());
  out.writeln("P     =", sg::feller_extinction_probability(n0, 0.5, 1.0, 50.0).items<double>());
  out.writeln("limit =", n0.mul(-1.0).exp().items<double>());
}
