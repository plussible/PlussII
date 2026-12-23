#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace community = biology::population::community;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // one consumer on one nutrient in a chemostat: dilution D = 0.3 equals the mortality, supply S0 = 10, yield 1
  const auto mu_max = vec({1.0}), half = vec({2.0}), mortality = vec({0.3}), yield = vec({1.0});
  const auto rstar = community::r_star(mu_max, half, mortality);
  out.writeln("break-even nutrient R*        ", flat(rstar));
  out.writeln("uptake at R* (equals mortality) ", flat(community::monod(rstar, mu_max, half)));
  out.writeln("equilibrium consumer N*       ", flat(community::single_species_density(0.3, 10.0, rstar, mortality, yield)));
  // confirm by following the state (nutrient, consumer) for a long time
  const auto rate = [&](const pluss::Series &s) { return community::chemostat_rate(s, 0.3, 10.0, mu_max, half, mortality, yield); };
  const auto end = biology::dynamics::simulate(rate, vec({10.0, 0.1}), 0.0, 200.0, 4000);
  out.writeln("state after 200 time units    ", flat(end));
  // richer supply: the consumer density rises, the nutrient level stays at R*
  for (double supply : {5.0, 10.0, 20.0})
    out.writeln("supply ", std::vector<double>{supply}, " N* ", flat(community::single_species_density(0.3, supply, rstar, mortality, yield)));
}
