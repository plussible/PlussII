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
  const auto show = [&](const char *label, const quantum::RhfResult &r) {
    out.writeln(label, "  converged = ", r.converged.item<bool>() ? "yes" : "no", "  iterations = ", r.iterations, "  DIIS steps = ", r.diis_steps, "  E = ", r.total_energy.item<double>());
  };
  quantum::HfOptions base;
  base.energy_tolerance = 1e-12;
  base.gradient_tolerance = 1e-11;
  const auto reference = quantum::rhf(ints, 2, base);
  show("default (DIIS)       ", reference);
  // switch off the extrapolation: a plain fixed-point iteration reaches the same energy in more steps
  auto plain = base;
  plain.diis_space = 0;
  show("no DIIS              ", quantum::rhf(ints, 2, plain));
  // damping mixes a fraction of the previous density into each new one
  auto damped = plain;
  damped.damping = 0.5;
  damped.max_iterations = 200;
  show("damping 0.5, no DIIS ", quantum::rhf(ints, 2, damped));
  // restart from a converged density, as a continuation or a hand-made guess would
  show("restart from density ", quantum::rhf(ints, 2, reference.density, base));
  // an iteration budget that is too small reports the failure in `converged` instead of pretending
  auto short_budget = base;
  short_budget.max_iterations = 3;
  show("3 iterations allowed ", quantum::rhf(ints, 2, short_budget));
}
