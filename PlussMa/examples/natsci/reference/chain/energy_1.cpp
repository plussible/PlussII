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
  const auto up = ch::energy(rod, pluss::make_series({std::numbers::pi / 2.0}), pluss::make_series({0.0}));
  out.writeln("up: kinetic =", up.kinetic.item<double>(), " potential =", up.potential.item<double>(), " m g c =", 3.0 * 9.80665 * 0.3);
  const auto spin = ch::energy(rod, pluss::make_series({0.0}), pluss::make_series({2.0}));
  out.writeln("spinning: kinetic =", spin.kinetic.item<double>(), " closed form", 0.5 * (3.0 * 0.36 / 3.0) * 4.0, " total =", spin.total().item<double>());
}
