#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto angle = pluss::make_series({1.1, 1.2, 1.3});
  const loc::SlipParams p{.mass = 80.0, .stiffness = 20000.0, .rest_length = 1.0, .attack_angle = angle};
  const auto y = angle.mul(0.0).add(1.1), v = angle.mul(0.0).add(4.0);
  const auto step = loc::slip_apex_map(p, y, v);
  out.writeln("attack angle =", angle.items<double>(), " valid =", step.valid.items<bool>());
  out.writeln("stance time  =", step.stance_time.items<double>());
  out.writeln("peak force   =", step.peak_force.items<double>());
  out.writeln("next apex    =", step.apex_height.items<double>());
}
