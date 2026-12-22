#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // a uniform rod of 3 kg and 0.6 m: centre of mass at the middle, inertia m l^2 / 12 about it
  const auto mass = pluss::make_series({3.0}), length = pluss::make_series({0.6});
  const auto rod = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto zero = pluss::make_series({0.0});
  const auto acc = ch::forward_dynamics(rod, zero, zero, zero);
  out.writeln("qdd =", acc.items<double>(), " closed form", -3.0 * 9.80665 * 0.3 / (3.0 * 0.6 * 0.6 / 3.0));
}
