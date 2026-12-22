#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto m = pluss::make_series({0.0, 2.0, 0.5, 0.0}).reshape({2, 2});
  const auto ee = st::elasticity(m, st::dominant(m));
  for (int i = 0; i < 2; ++i)
    out.writeln(ee.select(0, i).items<double>());
  out.writeln("sum =", ee.sum().item<double>());
}
