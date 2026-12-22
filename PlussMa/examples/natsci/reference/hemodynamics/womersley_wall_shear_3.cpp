#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double rho = 1060.0, mu = 3.5e-3, r = 0.0125;
  const auto omega = pluss::make_series({0.8, 1.2, 2.0}).mul(2.0 * std::numbers::pi);
  const auto radius = omega.mul(0.0).add(r);
  const auto alpha = hemo::womersley_number(radius, omega, rho, mu);
  const auto tau = hemo::womersley_wall_shear(radius, alpha, omega, rho, mu, omega.mul(0.0).add(40.0));
  out.writeln("omega    =", omega.items<double>());
  out.writeln("alpha    =", alpha.items<double>());
  out.writeln("|tau_w|  =", tau.abs().items<double>(), "Pa");
}
