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
  const auto up = ch::forward_kinematics(limb, pluss::make_series({std::numbers::pi / 2.0, 0.0}));
  out.writeln("joints x =", up.joint_x.items<double>(), " y =", up.joint_y.items<double>());
  out.writeln("centres x =", up.com_x.items<double>(), " y =", up.com_y.items<double>());
}
