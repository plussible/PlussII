#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace hemo = biology::biomechanics::hemodynamics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // pulsatile flow in a 4 mm artery at a heart rate of 1.2 Hz, for blood (rho 1060, mu 3.5e-3): the velocity profile and the wall shear
  const double rho = 1060.0, mu = 3.5e-3, radius = 0.004, omega = 2.0 * 3.141592653589793 * 1.2, gradient = 100.0;
  const auto alpha = hemo::womersley_number(vec({radius}), vec({omega}), rho, mu);
  out.writeln("Womersley number = ", flat(alpha));
  const auto s = vec({0.0, 0.25, 0.5, 0.75, 0.95});
  const auto velocity = hemo::womersley_velocity(s, alpha.mul(0.0).add(flat(alpha)[0]), s.mul(0.0).add(omega), rho, s.mul(0.0).add(gradient));
  out.writeln("relative radius               ", flat(s));
  out.writeln("velocity amplitude (m/s)      ", flat(velocity.abs()));
  const auto flow = hemo::womersley_flow(vec({radius}), alpha, vec({omega}), rho, vec({gradient}));
  out.writeln("flow amplitude (mL/s)         ", flat(flow.abs().mul(1.0e6)));
  const auto shear = hemo::womersley_wall_shear(vec({radius}), alpha, vec({omega}), rho, mu, vec({gradient}));
  out.writeln("wall shear stress amplitude (Pa) = ", flat(shear.abs()));
  // pressure-wave speed from the pressure-area relation (Bramwell-Hill): area 5e-5 m^2, dA/dP = 1.2e-9 m^2/Pa
  out.writeln("wave speed (m/s) = ", flat(hemo::bramwell_hill(vec({5.0e-5}), rho, vec({1.2e-9}))));
}
