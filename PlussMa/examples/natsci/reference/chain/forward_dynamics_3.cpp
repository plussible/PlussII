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
  const auto q = pluss::make_series({0.2, 0.5}), zero = pluss::make_series({0.0, 0.0}), load = pluss::make_series({0.0, -30.0});
  const auto hold = ch::inverse_dynamics(limb, q, zero, zero, load);
  out.writeln("with the load  =", ch::forward_dynamics(limb, q, zero, hold, load).items<double>());
  out.writeln("load forgotten =", ch::forward_dynamics(limb, q, zero, hold).items<double>());
}
