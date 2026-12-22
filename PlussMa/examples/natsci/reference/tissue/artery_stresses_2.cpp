#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const tis::Hgo with_fibres{.c10 = 20.0, .k1 = 10.0, .k2 = 2.0, .kappa = 0.1, .gamma = 0.6};
  const tis::Hgo matrix_only{.c10 = 20.0, .k1 = 0.0, .k2 = 2.0, .kappa = 0.1, .gamma = 0.6};
  const auto lt = pluss::make_series({0.9, 1.0, 1.1, 1.2, 1.3}), lz = pluss::make_series({1.0, 1.0, 1.0, 1.0, 1.0});
  out.writeln("stretch      =", lt.items<double>());
  out.writeln("with fibres  =", tis::artery_stresses(with_fibres, lt, lz).theta_minus_radial.items<double>());
  out.writeln("matrix alone =", tis::artery_stresses(matrix_only, lt, lz).theta_minus_radial.items<double>());
}
