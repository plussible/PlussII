#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ctl = pluss::subsp::natsci::biology::metabolism::control;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const ctl::RateFn mm = [](const pluss::Series &x) { return x.mul(10.0).div(x.add(2.0)); };
  const auto s = pluss::make_series({0.5, 1.0, 2.0, 5.0});
  out.writeln("shape =", ctl::elasticities(mm, s.unsqueeze(-1)).sizes());
  out.writeln("elasticity =", ctl::elasticities(mm, s.unsqueeze(-1)).reshape({4}).items<double>());
  out.writeln("closed     =", s.add(2.0).square().reciprocal().mul(20.0).items<double>());
}
