#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace metabolism = biology::metabolism;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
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
  const auto biomass = vec({0.0, 0.0, 0.0, 0.0, 1.0});
  // the exact loopless range of one reaction by the loop-law mixed-integer problem: the slow, certain reference
  for (std::int64_t reaction : {1, 2, 4}) {
    const auto range = metabolism::loopless_range_exact(net, biomass, reaction);
    out.writeln("reaction ", std::vector<double>{static_cast<double>(reaction)}, " loopless range ", std::vector<double>{range.first, range.second});
  }
  const auto fast = metabolism::loopless_flux_variability(net, biomass);
  out.writeln("loopless_flux_variability for reactions 1, 2, 4 ", std::vector<double>{(fast.minimum).reshape({-1}).select(0, 1).item<double>(), (fast.maximum).reshape({-1}).select(0, 1).item<double>(), (fast.minimum).reshape({-1}).select(0, 2).item<double>(), (fast.maximum).reshape({-1}).select(0, 2).item<double>(), (fast.minimum).reshape({-1}).select(0, 4).item<double>(), (fast.maximum).reshape({-1}).select(0, 4).item<double>()});
}
