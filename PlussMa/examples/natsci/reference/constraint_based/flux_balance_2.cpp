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
  for (const auto &c : {pluss::make_series({0.0, 1.0, 0.0, 0.0}), pluss::make_series({0.0, -1.0, 0.0, 0.0}), pluss::make_series({0.0, 1.0, 1.0, 0.0})}) {
    const auto s = met::flux_balance(net, c);
    out.writeln("objective =", c.items<double>(), " optimum =", s.objective.item<double>(), " flux =", s.flux.items<double>());
  }
}
