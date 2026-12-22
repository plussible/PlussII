#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto q = pluss::make_series({0.4, 0.8}), qd = pluss::make_series({1.0, -1.5}), qdd = pluss::make_series({3.0, -2.0});
  const auto tau = ch::inverse_dynamics(limb, q, qd, qdd);
  const auto back = ch::forward_dynamics(limb, q, qd, tau);
  out.writeln("torques       =", tau.items<double>());
  out.writeln("accelerations =", back.items<double>());
  out.writeln("largest difference =", back.sub(qdd).abs().amax().item<double>());
}
