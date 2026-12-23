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
  // a polymer in water at 298 K: bond length 0.5 nm, bead friction zeta = 6 pi eta_s a for a bead radius of 0.125 nm
  const double kt = 4.114e-21, eta_s = 8.9e-4, a = 0.125e-9, b = 0.5e-9;
  const double zeta = 6.0 * std::numbers::pi * eta_s * a;
  // the interaction parameter that follows from these numbers: h* = zeta / (eta_s b sqrt(12 pi^3))
  const double h_star = zeta / (eta_s * b * std::sqrt(12.0 * std::pow(std::numbers::pi, 3.0)));
  out.writeln("zeta (kg/s) = ", zeta, "   h* = ", h_star);
  // diffusion of the whole chain with and without hydrodynamic interaction, and the hydrodynamic radius kT / (6 pi eta_s D)
  for (const std::int64_t n : {20, 80, 320}) {
    const double d_zimm = pd::zimm_diffusion(n, h_star, zeta, kt);
    const double d_rouse = flat(pd::rouse_diffusion(n, vec({zeta}), kt))[0];
    out.writeln("N = ", n, "   D Rouse = ", d_rouse, "   D Zimm = ", d_zimm, "   R_h (nm) = ", kt / (6.0 * std::numbers::pi * eta_s * d_zimm) * 1e9);
  }
}
