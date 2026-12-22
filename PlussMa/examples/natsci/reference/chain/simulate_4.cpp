#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto q0 = pluss::make_series({0.2, 0.5}), zero = pluss::make_series({0.0, 0.0}), load = pluss::make_series({0.0, -30.0});
  const auto hold = ch::inverse_dynamics(limb, q0, zero, zero, load);
  const auto path = ch::simulate(limb, [&](double, const pluss::Series &, const pluss::Series &) { return hold; }, q0, zero, 0.0, 0.5, 100, [&](double, const pluss::Series &) { return load; });
  out.writeln("largest displacement =", path.q.back().sub(q0).abs().amax().item<double>());
}
