#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0), 0.0);
  const auto e = ch::energy(limb, pluss::make_series({0.3, 0.9}), pluss::make_series({1.0, -1.0}));
  out.writeln("potential =", e.potential.item<double>(), " kinetic =", e.kinetic.item<double>());
}
