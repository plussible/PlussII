#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace quantum = pluss::ma::natsci::chemistry::quantum;
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// a lopsided two-orbital model, such as a heteronuclear diatomic: the two basis functions have different core energies, so the
// converged orbitals are not fixed by symmetry and the iteration has real work to do
static quantum::AoIntegrals lopsided() {
  return {pluss::series::make({{1.0, 0.2}, {0.2, 1.0}}),
          pluss::series::make({{-1.2, -0.25}, {-0.25, -0.4}}),
          pluss::series::make(std::vector<double>{0.53, 0.06, 0.06, 0.29, 0.06, 0.0125, 0.0125, 0.01, 0.06, 0.0125, 0.0125, 0.01, 0.29, 0.01, 0.01, 0.25}, {2, 2, 2, 2}),
          pluss::series::make(0.7)};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8).with_sep(""));
  const auto ints = lopsided();
  quantum::HfOptions options;
  options.energy_tolerance = 1e-12;
  options.gradient_tolerance = 1e-11;
  const auto r = quantum::rhf(ints, 2, options);
  out.writeln("converged        ", r.converged.item<bool>() ? "yes" : "no", "   iterations = ", r.iterations, "   DIIS steps = ", r.diis_steps);
  out.writeln("total energy     ", r.total_energy.item<double>());
  out.writeln("orbital energies ", flat(r.orbital_energy));
  out.writeln("gradient rms     ", r.gradient_rms.item<double>());
  // the density matrix P = 2 C_occ C_occ^T counts the electrons through tr(P S) and satisfies P S P = 2 P
  const auto ps = r.density.matmul(ints.overlap);
  out.writeln("electrons tr(PS) ", ps.diagonal(0, -2, -1).sum().item<double>());
  out.writeln("|PSP - 2P| max   ", ps.matmul(r.density).sub(r.density.mul(2.0)).abs().max().item<double>());
  // the orbitals are orthonormal in the overlap metric: C^T S C = 1
  out.writeln("C^T S C          ", flat(r.coefficients.transpose(-2, -1).matmul(ints.overlap).matmul(r.coefficients)));
}
