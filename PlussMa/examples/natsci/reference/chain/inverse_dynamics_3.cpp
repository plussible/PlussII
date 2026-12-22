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
  const auto t = pluss::series::linspace(0.0, 1.0, 5, pluss::ScalarType::Float64);
  const auto q = pluss::series::pile({t.mul(0.8).sub(0.4), t.mul(-0.6)}, -1);
  const auto qd = pluss::series::pile({t.mul(0.0).add(0.8), t.mul(0.0).sub(0.6)}, -1);
  const auto tau = ch::inverse_dynamics(limb, q, qd, q.mul(0.0));
  out.writeln("shape =", tau.sizes());
  out.writeln("hip  =", tau.select(1, 0).items<double>());
  out.writeln("knee =", tau.select(1, 1).items<double>());
}
