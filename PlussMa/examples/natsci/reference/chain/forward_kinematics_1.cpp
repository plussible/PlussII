#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto straight = ch::forward_kinematics(limb, pluss::make_series({0.0, 0.0}));
  out.writeln("straight: x =", straight.joint_x.items<double>(), " y =", straight.joint_y.items<double>());
  const auto bent = ch::forward_kinematics(limb, pluss::make_series({0.0, std::numbers::pi / 2.0}));
  out.writeln("bent:     x =", bent.joint_x.items<double>(), " y =", bent.joint_y.items<double>());
}
