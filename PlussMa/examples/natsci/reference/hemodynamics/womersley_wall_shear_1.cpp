#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const double rho = 1000.0, mu = 1.0e-3, r = 0.005, a = 10.0;
  const double omega = 0.05 * 0.05 * mu / (rho * r * r);  // alpha = 0.05
  const auto tau = hemo::womersley_wall_shear(pluss::make_series({r}), pluss::make_series({0.05}), pluss::make_series({omega}), rho, mu, pluss::make_series({a}));
  out.writeln("Re tau_w =", tau.re.items<double>(), " A R / 2 =", a * r / 2.0);
  out.writeln("Im tau_w =", tau.im.items<double>());
}
