#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n0 = pluss::make_series({10.0});
  for (double t : {0.5, 1.0, 2.0, 4.0}) {
    const auto v = sg::lognormal_variance(n0, 0.4, 0.5, t);
    const auto m = sg::lognormal_mean(n0, 0.4, t);
    out.writeln("t =", t, " variance =", v.items<double>(), " sd / mean =", v.sqrt().div(m).items<double>());
  }
}
