#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace lp = pluss::subsp::math::linprog;
  // two metabolites A, B. R1: uptake -> A (0..10); R2, R3: two parallel A -> B (0..6 each); R4: export B -> (objective)
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 6.0, 6.0, 1000.0})};
  const auto export_flux = pluss::make_series({0.0, 0.0, 0.0, 1.0});
  const auto base = met::flux_balance(net, export_flux);
  const met::Network tighter{.stoichiometry = stoich, .lower = net.lower, .upper = pluss::make_series({7.0, 6.0, 6.0, 1000.0})};
  const auto warm = met::flux_balance(tighter, export_flux, met::exact_options(), &base);
  const auto cold = met::flux_balance(tighter, export_flux);
  out.writeln("warm =", warm.objective.item<double>(), " cold =", cold.objective.item<double>());
  lp::Options ipm;
  ipm.method = lp::Method::InteriorPoint;
  out.writeln("interior point error =", met::flux_balance(net, export_flux, ipm).objective.sub(10.0).abs().item<double>());
}
