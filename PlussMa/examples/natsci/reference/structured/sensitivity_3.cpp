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
  const auto s = st::sensitivity(st::dominant(m));
  out.writeln("fertility sensitivities =", s.select(0, 0).items<double>());
  out.writeln("survival sensitivities  =", pluss::make_series({s.select(0, 1).select(0, 0).item<double>(), s.select(0, 2).select(0, 1).item<double>(), s.select(0, 3).select(0, 2).item<double>()}).items<double>());
}
