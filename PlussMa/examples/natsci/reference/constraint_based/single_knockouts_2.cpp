#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network wide{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 10.0, 10.0, 1000.0})};
  const auto k = met::single_knockouts(wide, pluss::make_series({0.0, 0.0, 0.0, 1.0}));
  out.writeln("ratio     =", k.ratio.items<double>());
  out.writeln("essential reactions =", k.ratio.lt(1e-6).sum().item<double>());
}
