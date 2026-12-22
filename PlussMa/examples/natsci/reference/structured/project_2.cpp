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
  const auto n0 = pluss::make_series({100.0, 0.0, 0.0, 0.0,  0.0, 50.0, 0.0, 0.0,  10.0, 10.0, 10.0, 10.0}).reshape({3, 4});
  const auto n = st::project(m, n0, 30);
  out.writeln("shape =", n.sizes());
  out.writeln("stage shares (lane 0) =", n.select(0, 0).div(n.select(0, 0).sum()).items<double>());
  out.writeln("stage shares (lane 2) =", n.select(0, 2).div(n.select(0, 2).sum()).items<double>());
  out.writeln("stable distribution   =", st::dominant(m).right.items<double>());
}
