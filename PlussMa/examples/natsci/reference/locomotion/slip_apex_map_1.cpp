#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const loc::SlipParams p{.mass = 80.0, .stiffness = 20000.0, .rest_length = 1.0, .attack_angle = 1.2};
  const auto y = pluss::make_series({1.05}), v = pluss::make_series({4.0});
  const auto step = loc::slip_apex_map(p, y, v);
  out.writeln("valid =", step.valid.items<bool>(), " next apex height =", step.apex_height.items<double>(), " speed =", step.apex_speed.items<double>());
  out.writeln("energy before =", y.mul(9.80665).add(v.square().mul(0.5)).items<double>(), " after =", step.apex_height.mul(9.80665).add(step.apex_speed.square().mul(0.5)).items<double>());
  out.writeln("stance time =", step.stance_time.items<double>(), " peak force =", step.peak_force.items<double>());
}
