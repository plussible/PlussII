#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  namespace st = pluss::subsp::natsci::biology::population::structured;
  const auto a = pluss::make_series({0.0, 1.5, 3.0,  0.4, 0.3, 0.0,  0.0, 0.5, 0.8}).reshape({3, 3});
  const auto mask = pluss::make_series({0.0, 1.0, 1.0,  0.0, 0.0, 0.0,  0.0, 0.0, 0.0}).reshape({3, 3});
  const auto worse = pluss::make_series({0.0, 1.2, 2.4,  0.3, 0.3, 0.0,  0.0, 0.5, 0.7}).reshape({3, 3});
  const auto c = demo::ltre_fixed(a, worse);
  out.writeln("sum of contributions =", c.sum().item<double>());
  out.writeln("lambda difference    =", st::dominant(a).lambda.sub(st::dominant(worse).lambda).item<double>());
}
