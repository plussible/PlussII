#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto gamma = pluss::make_series({0.3, 0.7854, 1.2});
  const tis::Hgo m{.c10 = 20.0, .k1 = 10.0, .k2 = 2.0, .kappa = 0.0, .gamma = gamma};
  const auto lt = gamma.mul(0.0).add(1.2), lz = gamma.mul(0.0).add(1.2);
  const auto s = tis::artery_stresses(m, lt, lz);
  out.writeln("fibre angle   =", gamma.items<double>());
  out.writeln("circumferential =", s.theta_minus_radial.items<double>());
  out.writeln("axial           =", s.axial_minus_radial.items<double>());
}
