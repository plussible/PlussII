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

using pluss::Series;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  const auto ints = h2_integrals();
  // by symmetry the orbitals are the bonding g = (1 + 2) / sqrt(2 (1 + S)) and the antibonding u = (1 - 2) / sqrt(2 (1 - S))
  const double s = 0.6593;
  const auto g = pluss::series::make({1.0, 1.0}).div(std::sqrt(2.0 * (1.0 + s)));
  const auto u = pluss::series::make({1.0, -1.0}).div(std::sqrt(2.0 * (1.0 - s)));
  const auto core = [&](const Series &a) { return pluss::series::einsum("i,ij,j->", {a, ints.core, a}).item<double>(); };
  const auto coulomb = [&](const Series &a, const Series &b) { return pluss::series::einsum("i,j,ijkl,k,l->", {a, a, ints.eri, b, b}).item<double>(); };
  const auto exchange = [&](const Series &a, const Series &b) { return pluss::series::einsum("i,j,ijkl,k,l->", {a, b, ints.eri, a, b}).item<double>(); };
  const double nuclear = ints.nuclear_energy.item<double>();
  // the triplet has one electron in each orbital, so it feels their Coulomb repulsion minus the exchange between equal spins
  out.writeln("triplet from the orbitals  E = ", nuclear + core(g) + core(u) + coulomb(g, u) - exchange(g, u));
  out.writeln("triplet from uhf           E = ", quantum::uhf(ints, 2, 0).total_energy.item<double>());
  // H2+ has one electron, so there is no repulsion at all: E = <g|h|g> + nuclear repulsion
  out.writeln("cation from the orbital    E = ", nuclear + core(g));
  out.writeln("cation from uhf            E = ", quantum::uhf(ints, 1, 0).total_energy.item<double>());
}
