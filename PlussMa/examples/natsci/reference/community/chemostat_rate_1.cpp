#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const double dilution = 0.2, supply = 10.0;
  const auto mu_max = pluss::make_series({1.0}), half = pluss::make_series({2.0}), mortality = pluss::make_series({0.2}), yield = pluss::make_series({0.5});
  const auto rstar = com::r_star(mu_max, half, mortality);
  const auto n = rstar.neg().add(supply).mul(dilution * 0.5 / 0.2);
  const auto state = pluss::series::unite({rstar, n}, -1);
  out.writeln("R* =", rstar.items<double>(), " N* =", n.items<double>());
  out.writeln("rates at equilibrium =", com::chemostat_rate(state, dilution, supply, mu_max, half, mortality, yield).items<double>());
}
