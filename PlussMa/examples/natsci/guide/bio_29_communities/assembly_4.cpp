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
  // the yield matters: the same break-even level supports more consumers when each unit of nutrient makes more of them
  const auto mu_max = vec({1.0, 1.0}), half = vec({2.0, 2.0}), mortality = vec({0.3, 0.3});
  const auto rstar = community::r_star(mu_max, half, mortality);
  out.writeln("break-even levels             ", flat(rstar));
  out.writeln("N* for yields (1, 2)          ", flat(community::single_species_density(0.3, 10.0, rstar, mortality, vec({1.0, 2.0}))));
  // a nutrient supply below R* cannot support the consumer: the formula returns a negative density, which means no population
  out.writeln("supply 0.5 (below R* = 0.857) ", flat(community::single_species_density(0.3, 0.5, rstar, mortality, vec({1.0, 1.0}))));
}
