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
  const auto free_end = ch::inverse_dynamics(rod, zero, zero, zero);
  const auto loaded = ch::inverse_dynamics(rod, zero, zero, zero, pluss::make_series({0.0, -20.0}));
  out.writeln("free end =", free_end.items<double>(), " loaded =", loaded.items<double>(), " difference", loaded.sub(free_end).items<double>(), " 20 l =", 20.0 * 0.6);
}
