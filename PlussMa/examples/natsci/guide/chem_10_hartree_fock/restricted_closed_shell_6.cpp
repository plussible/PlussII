#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <functional>
using namespace pluss::tils;
namespace quantum = pluss::ma::natsci::chemistry::quantum;

// a lopsided two-orbital model, such as a heteronuclear diatomic: the two basis functions have different core energies, so the
// converged orbitals are not fixed by symmetry and the iteration has real work to do
static quantum::AoIntegrals lopsided() {
  return {pluss::series::make({{1.0, 0.2}, {0.2, 1.0}}),
          pluss::series::make({{-1.2, -0.25}, {-0.25, -0.4}}),
          pluss::series::make(std::vector<double>{0.53, 0.06, 0.06, 0.29, 0.06, 0.0125, 0.0125, 0.01, 0.06, 0.0125, 0.0125, 0.01, 0.29, 0.01, 0.01, 0.25}, {2, 2, 2, 2}),
          pluss::series::make(0.7)};
}

static void attempt(OutputEngine &out, const char *label, const std::function<void()> &call) {
  try { call(); out.writeln(label, "  no error"); } catch (const pluss::Error &e) { out.writeln(label, "  ", e.message()); }
}

int main() {
  OutputEngine out;
  const auto ints = lopsided();
  // a closed-shell calculation needs an even number of electrons that fit in the basis
  attempt(out, "three electrons:   ", [&] { (void)quantum::rhf(ints, 3); });
  attempt(out, "six electrons:     ", [&] { (void)quantum::rhf(ints, 6); });
  // the matrices must be symmetric: a core Hamiltonian typed with one off-diagonal element wrong is refused
  auto skewed = ints;
  skewed.core = pluss::series::make({{-1.2, -0.25}, {-0.2, -0.4}});
  attempt(out, "asymmetric core:   ", [&] { (void)quantum::rhf(skewed, 2); });
  // two basis functions that are the same function make the overlap singular
  auto duplicate = ints;
  duplicate.overlap = pluss::series::make({{1.0, 1.0}, {1.0, 1.0}});
  attempt(out, "duplicate orbitals:", [&] { (void)quantum::rhf(duplicate, 2); });
  // the repulsion tensor has to match the basis size
  auto wrong = ints;
  wrong.eri = pluss::series::make(std::vector<double>(8, 0.1), {2, 2, 2});
  attempt(out, "eri of rank three: ", [&] { (void)quantum::rhf(wrong, 2); });
}
