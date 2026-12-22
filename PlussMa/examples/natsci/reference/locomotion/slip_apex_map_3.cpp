#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const loc::SlipParams p{.mass = 80.0, .stiffness = 20000.0, .rest_length = 1.0, .attack_angle = 1.2};
  const auto y = pluss::make_series({0.90, 1.05});
  const auto step = loc::slip_apex_map(p, y, pluss::make_series({4.0, 4.0}));
  out.writeln("touchdown height =", std::sin(1.2));
  out.writeln("apex heights =", y.items<double>(), " valid =", step.valid.items<bool>());
}
