#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0), 0.0);
  const double q2 = 0.9, w1 = 1.5, w2 = -2.0, k = 1.5 * 0.5 * 0.2 * std::sin(q2);
  const auto h = ch::bias_forces(limb, pluss::make_series({0.3, q2}), pluss::make_series({w1, w2}));
  out.writeln("h =", h.items<double>());
  out.writeln("closed form =", std::vector<double>{-k * (2.0 * w1 * w2 + w2 * w2), k * w1 * w1});
}
