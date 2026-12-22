#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto x0 = pluss::make_series({-0.05}), v0 = pluss::make_series({0.4});
  const auto times = pluss::make_series({0.0, 0.2, 0.4, 0.6});
  const auto s = loc::lipm_state(x0.expand({4}), v0.expand({4}), times, tc.expand({4}));
  out.writeln("t  =", times.items<double>());
  out.writeln("x  =", s.x.items<double>());
  out.writeln("v  =", s.v.items<double>());
  out.writeln("v^2 - x^2/tc^2 =", s.v.square().sub(s.x.div(tc).square()).items<double>());
}
