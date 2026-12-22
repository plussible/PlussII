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
  const double m = 3.0, l = 0.6, c = 0.3, inertia = m * l * l / 12.0;
  const auto tau = ch::inverse_dynamics(rod, pluss::make_series({0.0}), pluss::make_series({0.0}), pluss::make_series({2.0}));
  out.writeln("torque =", tau.items<double>(), " closed form", (inertia + m * c * c) * 2.0 + m * 9.80665 * c);
}
