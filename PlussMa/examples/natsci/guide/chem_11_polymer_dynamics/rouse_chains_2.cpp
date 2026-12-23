#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace pd = chemistry::polymer_dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(4).with_sep(""));
  // a chain of N = 50 beads: friction 1e-12 kg/s per bead, bond length 1 nm, kT at 298 K
  const double kt = 4.114e-21, b = 1e-9;
  const std::int64_t n = 50;
  const auto zeta = vec({1e-12});
  const auto tau = pd::rouse_relaxation_times(n, zeta, b, kt);  // [1, N-1]
  out.writeln("tau_1 .. tau_4 (s)       ", flat(tau.slice(-1, 0, 4, 1)));
  // the long-chain formula tau_p = zeta N^2 b^2 / (3 pi^2 kT p^2) for the slowest modes
  const auto p = pluss::series::arange(1, 5, 1, pluss::ScalarType::Float64);
  out.writeln("long-chain formula (s)   ", flat(p.square().mul(3.0 * std::numbers::pi * std::numbers::pi * kt).reciprocal().mul(1e-12 * n * n * b * b)));
  // diffusion of the whole chain: kT / (N zeta)
  out.writeln("D (m^2/s)                ", flat(pd::rouse_diffusion(n, zeta, kt)));
  // the zero-shear viscosity contribution of one chain per cubic metre
  out.writeln("eta / (c kT)  (s)        ", flat(pd::rouse_viscosity(tau, 1.0, kt).div(kt)));
}
