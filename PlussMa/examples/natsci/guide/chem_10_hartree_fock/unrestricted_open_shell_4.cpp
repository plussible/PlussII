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
  // the same integrals, with the two electrons paired (singlet) and parallel (triplet)
  const auto ints = h2_integrals();
  const auto singlet = quantum::uhf(ints, 1, 1);
  const auto triplet = quantum::uhf(ints, 2, 0);
  out.writeln("triplet - singlet (hartree) ", triplet.total_energy.item<double>() - singlet.total_energy.item<double>());
  // the nuclear repulsion is a constant in the energy: three values of it are three lanes of one call, and every lane has the same gap
  auto batch = ints;
  batch.nuclear_energy = pluss::series::make(std::vector<double>{0.5, 1.0 / 1.4, 1.2}, {3});
  const auto s3 = quantum::uhf(batch, 1, 1);
  const auto t3 = quantum::uhf(batch, 2, 0);
  out.writeln("nuclear energy      ", flat(batch.nuclear_energy));
  out.writeln("singlet energy      ", flat(s3.total_energy));
  out.writeln("triplet energy      ", flat(t3.total_energy));
  out.writeln("triplet - singlet   ", flat(t3.total_energy.sub(s3.total_energy)));
  // the electron-electron part does move the gap: scale every repulsion integral by 0.8
  auto weak = ints;
  weak.eri = ints.eri.mul(0.8);
  out.writeln("gap with 0.8 x eri  ", quantum::uhf(weak, 2, 0).total_energy.item<double>() - quantum::uhf(weak, 1, 1).total_energy.item<double>());
}
