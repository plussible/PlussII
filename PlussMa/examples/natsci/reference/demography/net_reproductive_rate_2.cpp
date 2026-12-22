#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace st = pluss::subsp::natsci::biology::population::structured;
  const auto mask = pluss::make_series({0.0, 1.0, 0.0, 0.0}).reshape({2, 2});
  for (double f : {0.5, 1.0, 2.0}) {
    const auto a = pluss::make_series({0.0, f, 0.5, 0.5}).reshape({2, 2});
    out.writeln("fertility =", f, " R0 =", demo::net_reproductive_rate(a, mask).item<double>(), " lambda =", st::dominant(a).lambda.item<double>());
  }
}
