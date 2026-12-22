#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  // Axial force balance: pi R^2 A = 2 pi R tau_w + i rho omega Q, from the flow and the wall shear of the same oscillation.
  const double rho = 1060.0, mu = 3.5e-3, r = 0.0125, omega = 7.5, a = 40.0;
  const double alpha = r * std::sqrt(omega * rho / mu);
  const auto R = pluss::make_series({r}), Al = pluss::make_series({alpha}), W = pluss::make_series({omega}), G = pluss::make_series({a});
  const auto q = hemo::womersley_flow(R, Al, W, rho, G);
  const auto tau = hemo::womersley_wall_shear(R, Al, W, rho, mu, G);
  const auto flow = pluss::series::complex(q.re, q.im);
  const auto shear = pluss::series::complex(tau.re, tau.im);
  const auto i_rho_omega = pluss::series::complex(W.mul(0.0), W.mul(rho));
  const auto rhs = shear.mul(2.0 * std::numbers::pi * r).add(i_rho_omega.mul(flow));
  out.writeln("alpha                        =", alpha);
  out.writeln("pi R^2 A                     =", std::numbers::pi * r * r * a);
  out.writeln("2 pi R tau_w + i rho omega Q : real part =", rhs.real().items<double>(), " imaginary part =", rhs.imag().items<double>());
}
