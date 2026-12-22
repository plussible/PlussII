#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto knee = pluss::series::linspace(0.0, 2.0, 5, pluss::ScalarType::Float64);
  const auto q = pluss::series::pile({knee.mul(0.0).add(0.3), knee}, -1);
  const auto k = ch::forward_kinematics(limb, q);
  const auto reach = k.joint_x.select(1, 2).square().add(k.joint_y.select(1, 2).square()).sqrt();
  out.writeln("shape of joint_x =", k.joint_x.sizes());
  out.writeln("reach  =", reach.items<double>());
  out.writeln("closed =", knee.cos().mul(2.0 * 0.5 * 0.4).add(0.5 * 0.5 + 0.4 * 0.4).sqrt().items<double>());
}
