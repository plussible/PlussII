#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace pd = chemistry::polymer_dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  const double kt = 4.114e-21, b = 1e-9, c = 1e24;  // chains per cubic metre
  const auto zeta = vec({1e-12});
  // stress relaxation of a melt of 50-bead chains: G(t) = c kT sum_p exp(-2 t / tau_p)
  out.print_defaults(PrintOptions{}.sci(4).with_sep(""));
  const auto tau = pd::rouse_relaxation_times(50, zeta, b, kt);
  const auto t = vec({1e-10, 1e-9, 1e-8, 1e-7, 1e-6});
  const auto g = pd::rouse_modulus(t, tau, c, kt);  // [1, T]
  out.writeln("t (s)      ", flat(t));
  out.writeln("G(t) (Pa)  ", flat(g));
  // doubling the chain length: diffusion halves and the viscosity quadruples
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  for (const std::int64_t n : {20, 40, 80}) {
    const auto tn = pd::rouse_relaxation_times(n, zeta, b, kt);
    const double d = flat(pd::rouse_diffusion(n, zeta, kt))[0];
    const double eta = flat(pd::rouse_viscosity(tn, c, kt))[0];
    out.writeln("N = ", n, "   D N / (kT/zeta) = ", d * n * 1e-12 / kt, "   eta / (c zeta b^2 N^2) = ", eta / (c * 1e-12 * b * b * n * n));
  }
}
