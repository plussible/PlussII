#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0), 1.62);
  out.writeln("links =", limb.links(), " gravity =", limb.gravity);
  out.writeln("holding torque with the limb horizontal =", ch::inverse_dynamics(limb, pluss::make_series({0.0, 0.0}), pluss::make_series({0.0, 0.0}), pluss::make_series({0.0, 0.0})).items<double>());
}
