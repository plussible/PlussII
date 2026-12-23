#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace quantum = pluss::ma::natsci::chemistry::quantum;
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// H2 in a minimal basis at a bond length of 1.4 bohr: the two 1s functions on the two nuclei.
// overlap S, core Hamiltonian h = T + V, and the repulsion integrals (mu nu | lambda sigma) with axes (mu, nu, lambda, sigma).
static quantum::AoIntegrals h2_integrals() {
  const double j11 = 0.7746, j12 = 0.5697, x = 0.4441, k12 = 0.2970;
  const std::vector<double> eri = {
      // (11|11) (11|12) (11|21) (11|22)     (12|11) (12|12) (12|21) (12|22)
      j11, x, x, j12, x, k12, k12, x,
      // (21|11) (21|12) (21|21) (21|22)     (22|11) (22|12) (22|21) (22|22)
      x, k12, k12, x, j12, x, x, j11};
  return {pluss::series::make({{1.0, 0.6593}, {0.6593, 1.0}}),
          pluss::series::make({{-1.1204, -0.9584}, {-0.9584, -1.1204}}),
          pluss::series::make(eri, {2, 2, 2, 2}),
          pluss::series::make(1.0 / 1.4)};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  const auto ints = h2_integrals();
  const auto show = [&](const char *label, const quantum::UhfResult &r) {
    out.writeln(label, " E = ", r.total_energy.item<double>(), "   <S^2> = ", r.spin_squared.item<double>(), "   converged = ", r.converged.item<bool>() ? "yes" : "no");
  };
  // the closed-shell molecule: one alpha and one beta electron reproduce the restricted result and a singlet <S^2> = 0
  show("singlet  (1 alpha, 1 beta)", quantum::uhf(ints, 1, 1));
  // two electrons with the same spin: the triplet, which has to put one of them in the antibonding orbital
  show("triplet  (2 alpha, 0 beta)", quantum::uhf(ints, 2, 0));
  // one electron: H2+, a doublet with <S^2> = 3/4
  show("cation   (1 alpha, 0 beta)", quantum::uhf(ints, 1, 0));
  out.writeln("restricted reference E = ", quantum::rhf(ints, 2).total_energy.item<double>());
}
