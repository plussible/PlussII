#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // two metabolites A, B. R1: uptake -> A (0..10); R2, R3: two parallel A -> B (0..6 each); R4: export B -> (objective)
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 6.0, 6.0, 1000.0})};
  const auto export_flux = pluss::make_series({0.0, 0.0, 0.0, 1.0});
  const auto s = met::sample_fluxes(net, 4, 500, 10, 7);
  out.writeln("samples shape =", s.fluxes.sizes());
  out.writeln("mean flux =", s.fluxes.mean(1, false).mean(0, false).items<double>());
  out.writeln("closed mean uptake =", 194.6666666667 / 34.0);
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("largest imbalance =", s.fluxes.matmul(stoich.t()).abs().amax().item<double>());
}
