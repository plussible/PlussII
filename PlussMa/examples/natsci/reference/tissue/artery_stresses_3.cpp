#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto lt = pluss::make_series({1.3}), lz = pluss::make_series({1.1});
  for (double kappa : {0.0, 1.0 / 3.0}) {
    const auto a = tis::artery_stresses({.c10 = 20.0, .k1 = 10.0, .k2 = 2.0, .kappa = kappa, .gamma = 0.4}, lt, lz).theta_minus_radial.items<double>()[0];
    const auto b = tis::artery_stresses({.c10 = 20.0, .k1 = 10.0, .k2 = 2.0, .kappa = kappa, .gamma = 1.1}, lt, lz).theta_minus_radial.items<double>()[0];
    out.writeln("kappa =", kappa, " stress at gamma 0.4 =", a, " at gamma 1.1 =", b);
  }
}
