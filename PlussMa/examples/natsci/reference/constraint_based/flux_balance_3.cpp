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
  const auto uptake = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto upper = net.upper.unsqueeze(0).expand({4, 4}).contiguous();
  const auto limit = pluss::make_series({1.0, 0.0, 0.0, 0.0}).unsqueeze(0);
  const met::Network lanes{.stoichiometry = stoich, .lower = net.lower.unsqueeze(0).expand({4, 4}).contiguous(), .upper = upper.mul(limit.neg().add(1.0)).add(uptake.unsqueeze(-1).mul(limit))};
  const auto s = met::flux_balance(lanes, export_flux.unsqueeze(0).expand({4, 4}).contiguous());
  out.writeln("uptake limit =", uptake.items<double>());
  out.writeln("optimum      =", s.objective.items<double>());
}
