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
  const met::Network pinned{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 3.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 3.0, 6.0, 1e300})};
  met::SamplingOptions options;
  options.bound_cap = 50.0;
  const auto s = met::sample_fluxes(pinned, 2, 200, 10, 5, options);
  out.writeln("fixed reaction =", s.fixed_reactions[0], " truncated sides =", s.truncated_bounds);
  out.writeln("R2 over all samples: smallest =", s.fluxes.select(2, 1).amin().item<double>(), " largest =", s.fluxes.select(2, 1).amax().item<double>());
}
