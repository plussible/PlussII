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
  const auto scale = pluss::make_series({0.8, 1.0, 1.2}).reshape({3, 1, 1});
  const auto treatments = a.mul(scale);
  const auto c = demo::ltre_fixed(treatments, a.unsqueeze(0).expand({3, 3, 3}).contiguous());
  out.writeln("shape =", c.sizes());
  out.writeln("sum per lane =", c.sum(-1, false).sum(-1, false).items<double>());
  out.writeln("lambda diff  =", st::dominant(treatments).lambda.sub(st::dominant(a).lambda).items<double>());
}
