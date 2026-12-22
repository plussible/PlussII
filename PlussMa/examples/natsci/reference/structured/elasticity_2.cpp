#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3});
  const auto m = st::leslie(fertility, survival);
  const auto ee = st::elasticity(m, st::dominant(m));
  for (int i = 0; i < 4; ++i)
    out.writeln(ee.select(0, i).items<double>());
  out.writeln("sum =", ee.sum().item<double>());
}
