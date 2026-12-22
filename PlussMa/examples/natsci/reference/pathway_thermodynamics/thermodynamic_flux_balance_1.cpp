#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // R1: -> A (uptake, 0..10), R2: A <-> B (net flux -10..10, obeys the second law), R3: B -> (export, 0..10); maximise the export
  const auto stoich = pluss::make_series({1.0, -1.0, 0.0,   0.0, 1.0, -1.0}).reshape({2, 3});
  const double rt = pth::gas_constant_kj() * 298.15;
  pth::TfaNetwork net{.stoichiometry = stoich, .dg0 = pluss::make_series({0.0, -5.0, 0.0}), .lower = {0.0, -10.0, 0.0}, .upper = {10.0, 10.0, 10.0}, .constrained = {0, 1, 0},
                      .c_min = {1e-6, 1e-6}, .c_max = {1e-2, 1e-2}, .objective = {0.0, 0.0, 1.0}};
  const auto r = pth::thermodynamic_flux_balance(net);
  out.writeln("status =", static_cast<int>(r.status), " objective =", r.objective);
  out.writeln("flux =", pluss::make_series(r.flux).items<double>(), " forward =", static_cast<int>(r.forward[1]));
  out.writeln("dG of R2 =", r.delta_g[1], " (kJ/mol)");
}
