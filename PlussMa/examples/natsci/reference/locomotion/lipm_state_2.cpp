#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto v0 = pluss::make_series({0.5});
  const auto x0 = tc.mul(v0).neg();
  const auto times = pluss::make_series({0.1, 0.5, 1.5, 3.0});
  const auto s = loc::lipm_state(x0.expand({4}), v0.expand({4}), times, tc.expand({4}));
  out.writeln("x  =", s.x.items<double>());
  out.writeln("closed form =", x0.expand({4}).mul(times.div(tc).neg().exp()).items<double>());
}
