#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tis::Hgo matrix_only{.c10 = 20.0, .k1 = 0.0};
  const auto lt = pluss::make_series({1.1, 1.3}), lz = pluss::make_series({1.0, 1.1});
  const auto lr = lt.mul(lz).reciprocal();
  const auto s = tis::artery_stresses(matrix_only, lt, lz);
  out.writeln("circumferential =", s.theta_minus_radial.items<double>(), " closed", lt.square().sub(lr.square()).mul(40.0).items<double>());
  out.writeln("axial           =", s.axial_minus_radial.items<double>(), " closed", lz.square().sub(lr.square()).mul(40.0).items<double>());
}
