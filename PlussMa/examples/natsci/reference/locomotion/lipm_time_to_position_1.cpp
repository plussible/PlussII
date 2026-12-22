#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto x0 = pluss::make_series({-0.1}), v0 = pluss::make_series({0.5}), x1 = pluss::make_series({0.2});
  const auto t = loc::lipm_time_to_position(x0, v0, x1, tc);
  out.writeln("time =", t.items<double>(), " position then =", loc::lipm_state(x0, v0, t, tc).x.items<double>());
}
