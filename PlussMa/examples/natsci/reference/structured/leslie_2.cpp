#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto fertility = pluss::make_series({0.0, 2.0, 0.0, 3.0}).reshape({2, 2});
  const auto survival = pluss::make_series({0.5, 0.25}).reshape({2, 1});
  const auto m = st::leslie(fertility, survival);
  out.writeln("shape =", m.sizes());
  out.writeln("lane 0 =", m.select(0, 0).flatten().items<double>());
  out.writeln("lane 1 =", m.select(0, 1).flatten().items<double>());
}
