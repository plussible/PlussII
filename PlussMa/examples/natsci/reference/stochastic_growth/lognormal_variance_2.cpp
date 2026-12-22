#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n0 = pluss::make_series({10.0, 10.0, 10.0});
  out.writeln("variance =", sg::lognormal_variance(n0, 0.4, 0.0, 2.0).items<double>());
  out.writeln("with s = 0.5 =", sg::lognormal_variance(n0, 0.4, 0.5, 2.0).items<double>());
}
