#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const loc::SlipParams p{.mass = 80.0, .stiffness = 20000.0, .rest_length = 1.0, .attack_angle = 1.2};
  const auto y = pluss::make_series({1.05}), v = pluss::make_series({4.0});
  const auto fine = loc::slip_apex_map(p, y, v, 1e-5).apex_height.amax().item<double>();
  for (double dt : {1e-3, 2e-4, 5e-5})
    out.writeln("dt =", dt, " difference from dt = 1e-5 =", loc::slip_apex_map(p, y, v, dt).apex_height.amax().item<double>() - fine);
}
