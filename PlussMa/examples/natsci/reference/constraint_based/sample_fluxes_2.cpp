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
  const auto a = met::sample_fluxes(net, 2, 50, 10, 3), b = met::sample_fluxes(net, 2, 50, 10, 3), c = met::sample_fluxes(net, 2, 50, 10, 4);
  out.writeln("same seed, largest difference =", a.fluxes.sub(b.fluxes).abs().amax().item<double>());
  out.writeln("other seed, largest difference =", a.fluxes.sub(c.fluxes).abs().amax().item<double>());
  out.writeln("Chebyshev centre =", a.chebyshev_centre.items<double>(), " margin =", a.chebyshev_radius);
}
