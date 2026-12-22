#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto c = ml::curves();
  const auto v = pluss::make_series({-0.8, -0.2, 0.3, 0.9});
  out.writeln("velocity round trip error =", c->force_velocity_inverse(c->force_velocity(v)).sub(v).abs().amax().item<double>());
  const auto f = pluss::make_series({0.1, 0.5, 1.0, 1.5});
  out.print_defaults(PrintOptions{}.fixed(5));
  out.writeln("tendon length at forces =", c->tendon_length_from_force(f).items<double>());
  out.writeln("tendon stiffness there  =", c->tendon_stiffness(c->tendon_length_from_force(f)).items<double>());
}
