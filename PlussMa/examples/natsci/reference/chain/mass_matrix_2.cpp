#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const double q2 = 40.0 * std::numbers::pi / 180.0;
  const auto m = ch::mass_matrix(limb, pluss::make_series({0.3, q2}));
  const double m1 = 2.0, l1 = 0.5, c1 = 0.25, i1 = m1 * l1 * l1 / 12.0, m2 = 1.5, l2 = 0.4, c2 = 0.2, i2 = m2 * l2 * l2 / 12.0;
  out.writeln("M11 =", m.select(0, 0).select(0, 0).item<double>(), " closed form", i1 + i2 + m1 * c1 * c1 + m2 * (l1 * l1 + c2 * c2 + 2.0 * l1 * c2 * std::cos(q2)));
  out.writeln("M12 =", m.select(0, 0).select(0, 1).item<double>(), " closed form", i2 + m2 * (c2 * c2 + l1 * c2 * std::cos(q2)));
  out.writeln("M21 =", m.select(0, 1).select(0, 0).item<double>());
  out.writeln("M22 =", m.select(0, 1).select(0, 1).item<double>(), " closed form", i2 + m2 * c2 * c2);
}
