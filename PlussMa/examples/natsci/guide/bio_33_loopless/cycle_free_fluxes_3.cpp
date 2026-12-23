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
  const auto biomass = vec({0.0, 0.0, 0.0, 0.0, 1.0});
  const auto plain = metabolism::flux_variability(net, biomass);
  const auto clean = metabolism::loopless_flux_variability(net, biomass);
  out.writeln("ordinary range, lowest   ", flat(plain.minimum));
  out.writeln("ordinary range, highest  ", flat(plain.maximum));
  out.writeln("loopless range, lowest   ", flat(clean.minimum));
  out.writeln("loopless range, highest  ", flat(clean.maximum));
  out.writeln("optimum                  ", flat(clean.optimum));
  // allow the cell to give up some biomass: 90% of the optimum is enough
  const auto relaxed = metabolism::loopless_flux_variability(net, biomass, 0.9);
  out.writeln("loopless, 90% of optimum, lowest  ", flat(relaxed.minimum));
  out.writeln("loopless, 90% of optimum, highest ", flat(relaxed.maximum));
}
