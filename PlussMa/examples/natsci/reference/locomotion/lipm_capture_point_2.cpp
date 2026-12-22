#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto x0 = pluss::make_series({0.0}), v0 = pluss::make_series({0.6});
  const auto foot = loc::lipm_capture_point(x0, v0, tc);
  const auto times = pluss::make_series({0.2, 0.6, 1.0});
  const auto s = loc::lipm_state(x0.sub(foot).expand({3}), v0.expand({3}), times, tc.expand({3}));
  out.writeln("foot at", foot.items<double>());
  out.writeln("capture point relative to the foot =", loc::lipm_capture_point(s.x, s.v, tc.expand({3})).items<double>());
}
