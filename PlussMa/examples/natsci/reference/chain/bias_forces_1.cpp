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
  const double q1 = 0.3, q2 = 0.9, g = 9.80665, m1 = 2.0, l1 = 0.5, c1 = 0.25, m2 = 1.5, c2 = 0.2;
  const auto h = ch::bias_forces(limb, pluss::make_series({q1, q2}), pluss::make_series({0.0, 0.0}));
  out.writeln("h =", h.items<double>());
  out.writeln("closed form =", std::vector<double>{(m1 * c1 + m2 * l1) * g * std::cos(q1) + m2 * c2 * g * std::cos(q1 + q2), m2 * c2 * g * std::cos(q1 + q2)});
}
