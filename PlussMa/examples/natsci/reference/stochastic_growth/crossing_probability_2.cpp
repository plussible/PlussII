#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto x = pluss::make_series({2.0, 2.0, 2.0, 1.1, 0.4, 3.0}).reshape({2, 3});
  out.writeln("one block, barrier 1.0: per-lane probability =", sg::crossing_probability(x, 1.0, 0.5, 1.0).items<double>());
}
