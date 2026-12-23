#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace metabolism = biology::metabolism;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
// metabolites A, B, C; reactions: 0 uptake -> A, 1 A -> B, 2 A -> C, 3 C -> B, 4 B -> biomass
static metabolism::Network bypass() {
  metabolism::Network net;
  net.stoichiometry = mat({{1.0, -1.0, -1.0, 0.0, 0.0}, {0.0, 1.0, 0.0, 1.0, -1.0}, {0.0, 0.0, 1.0, -1.0, 0.0}});
  net.lower = vec({0.0, 0.0, 0.0, 0.0, 0.0});
  net.upper = vec({10.0, 6.0, 100.0, 8.0, 100.0});
  return net;
}
// metabolites A, B, C; reactions: 0 uptake -> A, 1 A -> B, 2 B -> C, 3 C -> A, 4 B -> biomass. Reactions 1, 2, 3 form a cycle A -> B -> C -> A
static metabolism::Network looped() {
  metabolism::Network net;
  net.stoichiometry = mat({{1.0, -1.0, 0.0, 1.0, 0.0}, {0.0, 1.0, -1.0, 0.0, -1.0}, {0.0, 0.0, 1.0, -1.0, 0.0}});
  net.lower = vec({0.0, 0.0, 0.0, 0.0, 0.0});
  net.upper = vec({10.0, 1000.0, 1000.0, 1000.0, 1000.0});
  return net;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto net = looped();
  // boundary reactions exchange matter with the outside: exactly one metabolite is touched
  out.writeln("boundary reactions (1 = boundary) ", flat(metabolism::boundary_reactions(net)));
  // the objective is the biomass flux. The best flux is 10, but the cycle can carry any amount of extra flux without costing anything
  const auto biomass = vec({0.0, 0.0, 0.0, 0.0, 1.0});
  const auto best = metabolism::flux_balance(net, biomass);
  out.writeln("optimal biomass ", flat(best.objective));
  const auto range = metabolism::flux_variability(net, biomass);
  out.writeln("lowest flux of each reaction  ", flat(range.minimum));
  out.writeln("highest flux of each reaction ", flat(range.maximum));
}
