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

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto net = bypass();
  const auto biomass = vec({0.0, 0.0, 0.0, 0.0, 1.0});
  const metabolism::GeneRules rules({"g1", "g2", "g3 and g4", "g3 or g5", ""});
  // all single-gene deletions in one batched call: one lane per gene
  const auto single = metabolism::single_gene_knockouts(net, rules, biomass);
  for (std::size_t i = 0; i < rules.genes().size(); ++i)
    out.writeln("delete ", rules.genes()[i], "   biomass ", std::vector<double>{(single.objective).reshape({-1}).select(0, i).item<double>()}, "  fraction ", std::vector<double>{(single.ratio).reshape({-1}).select(0, i).item<double>()});
  // chosen sets of genes: g2 + g3 together, and g3 + g5 together (the two bypass enzymes and their backup)
  const auto sets = pluss::series::make({{0.0, 1.0, 1.0, 0.0, 0.0}, {0.0, 0.0, 1.0, 0.0, 1.0}}).to(pluss::ScalarType::Float64);
  const auto pair = metabolism::gene_knockouts(net, rules, biomass, sets);
  out.writeln("delete g2 and g3 together, biomass ", std::vector<double>{(pair.objective).reshape({-1}).select(0, 0).item<double>()}, "  fraction ", std::vector<double>{(pair.ratio).reshape({-1}).select(0, 0).item<double>()});
  out.writeln("delete g3 and g5 together, biomass ", std::vector<double>{(pair.objective).reshape({-1}).select(0, 1).item<double>()}, "  fraction ", std::vector<double>{(pair.ratio).reshape({-1}).select(0, 1).item<double>()});
}
