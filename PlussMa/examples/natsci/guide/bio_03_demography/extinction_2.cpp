#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace birth_death = population::birth_death;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a branching process: each individual leaves 0, 1, 2 or 3 offspring with probabilities 0.2, 0.3, 0.3, 0.2
  const auto offspring = vec({0.2, 0.3, 0.3, 0.2});
  out.writeln("mean offspring per individual     = ", flat(birth_death::offspring_mean(offspring)));
  out.writeln("probability of ultimate extinction = ", flat(birth_death::ultimate_extinction(offspring)));
  out.writeln("extinct by generation 0 to 8      = ", flat(birth_death::extinction_by_generation(offspring, 8)));
  // a harsher offspring distribution with mean below one dies out for certain
  out.writeln("mean 0.8: ultimate extinction     = ", flat(birth_death::ultimate_extinction(vec({0.5, 0.2, 0.3}))));
}
