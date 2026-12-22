#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0,  0.0, 0.8, 1.5, 0.5,  0.0, 2.0, 3.0, 1.5}).reshape({3, 4});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3,  0.6, 0.5, 0.3,  0.6, 0.5, 0.3}).reshape({3, 3});
  const auto m = st::leslie(fertility, survival);
  const auto ee = st::elasticity(m, st::dominant(m));
  out.writeln("shape =", ee.sizes());
  out.writeln("sum per lane =", ee.sum(-1, false).sum(-1, false).items<double>());
}
