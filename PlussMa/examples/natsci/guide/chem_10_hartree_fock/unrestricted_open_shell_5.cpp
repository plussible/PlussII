#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace quantum = pluss::ma::natsci::chemistry::quantum;
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

#include <functional>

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

static void attempt(OutputEngine &out, const char *label, const std::function<quantum::UhfResult()> &call) {
  try { const auto r = call(); out.writeln(label, "  E = ", r.total_energy.item<double>(), "  <S^2> = ", r.spin_squared.item<double>()); }
  catch (const pluss::Error &e) { out.writeln(label, "  ", e.message()); }
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  const auto ints = h2_integrals();
  // the electron counts are per spin: the call is uhf(integrals, alpha, beta), not the total
  attempt(out, "uhf(ints, 2, 1):      ", [&] { return quantum::uhf(ints, 2, 1); });
  attempt(out, "uhf(ints, 0, 0):      ", [&] { return quantum::uhf(ints, 0, 0); });
  // more electrons of one spin than the basis has orbitals
  attempt(out, "uhf(ints, 3, 0):      ", [&] { return quantum::uhf(ints, 3, 0); });
  // a DIIS space of one cannot extrapolate: use 0 to switch DIIS off, or 2 and more
  quantum::HfOptions bad;
  bad.diis_space = 1;
  attempt(out, "diis_space = 1:       ", [&] { return quantum::uhf(ints, 1, 1, bad); });
  // a restart density has to be symmetric: this one is not
  const quantum::UhfGuess lopsided{pluss::series::make({{1.0, 0.5}, {0.0, 0.0}}), pluss::series::zeros({2, 2})};
  attempt(out, "asymmetric restart:   ", [&] { return quantum::uhf(ints, 1, 0, lopsided); });
  // a valid call for comparison: two electrons of the same spin is the triplet, not a doublet
  attempt(out, "uhf(ints, 2, 0):      ", [&] { return quantum::uhf(ints, 2, 0); });
}
