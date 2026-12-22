#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  // J0'(z) = -J1(z), checked by a central difference at the complex point z = 1.5 + 0.7 i.
  const double h = 1e-5;
  const auto re = pluss::make_series({1.5}), im = pluss::make_series({0.7});
  const auto plus = hemo::bessel_j01({re.add(h), im});
  const auto minus = hemo::bessel_j01({re.sub(h), im});
  const auto at = hemo::bessel_j01({re, im});
  out.writeln("J0'(z) by central difference : Re =", plus.j0.re.sub(minus.j0.re).div(2.0 * h).items<double>(), " Im =", plus.j0.im.sub(minus.j0.im).div(2.0 * h).items<double>());
  out.writeln("-J1(z)                       : Re =", at.j1.re.neg().items<double>(), " Im =", at.j1.im.neg().items<double>());
}
