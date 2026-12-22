#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({3.0});
  for (double t : {0.5, 1.0, 2.0, 5.0, 20.0})
    out.writeln("t =", t, " P =", sg::feller_extinction_probability(n0, 0.5, 1.0, t).items<double>());
}
