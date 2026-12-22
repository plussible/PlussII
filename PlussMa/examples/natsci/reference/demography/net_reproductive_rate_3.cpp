#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace st = pluss::subsp::natsci::biology::population::structured;
  const auto a = pluss::make_series({0.0, 1.5, 3.0,  0.4, 0.3, 0.0,  0.0, 0.5, 0.8}).reshape({3, 3});
  const auto mask = pluss::make_series({0.0, 1.0, 1.0,  0.0, 0.0, 0.0,  0.0, 0.0, 0.0}).reshape({3, 3});
  const auto r0 = demo::net_reproductive_rate(a, mask);
  const auto lambda = st::dominant(a).lambda;
  out.writeln("R0 =", r0.item<double>(), " lambda =", lambda.item<double>(), " generation time =", r0.log().div(lambda.log()).item<double>());
}
