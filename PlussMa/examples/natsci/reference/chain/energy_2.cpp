#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto knee = pluss::series::linspace(0.0, 2.0, 5, pluss::ScalarType::Float64);
  const auto q = pluss::series::pile({knee.mul(0.0).add(0.3), knee}, -1);
  const auto qd = q.mul(0.0).add(1.0);
  const auto e = ch::energy(limb, q, qd);
  out.writeln("kinetic   =", e.kinetic.items<double>());
  out.writeln("potential =", e.potential.items<double>());
  out.writeln("total     =", e.total().items<double>());
}
