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

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // each reaction has a gene rule: "g3 and g4" is an enzyme complex that needs both genes, "g3 or g5" is a pair of isozymes of which one suffices,
  // and an empty rule means no gene is needed. Reactions: uptake, A->B, A->C, C->B, biomass
  const metabolism::GeneRules rules({"g1", "g2", "g3 and g4", "g3 or g5", ""});
  out.writeln("genes found, in order of appearance ", std::vector<double>{static_cast<double>(rules.gene_count())});
  for (const auto &g : rules.genes()) out.writeln("   ", g);
  // which reactions work when one gene is deleted? present = 1 means the gene is there
  const auto present = pluss::series::make({{1.0, 1.0, 1.0, 1.0, 1.0}, {1.0, 1.0, 0.0, 1.0, 1.0}, {1.0, 1.0, 1.0, 0.0, 1.0}, {1.0, 1.0, 1.0, 1.0, 0.0}}).to(pluss::ScalarType::Float64);
  const auto active = rules.active(present);
  out.writeln("activity of the five reactions, wild type          ", flat(active.select(0, 0)));
  out.writeln("activity with g3 deleted (complex and isozyme)     ", flat(active.select(0, 1)));
  out.writeln("activity with g4 deleted (the complex fails)       ", flat(active.select(0, 2)));
  out.writeln("activity with g5 deleted (the isozyme is covered)  ", flat(active.select(0, 3)));
  out.writeln("reaction mask for g3 deleted (1 = forced to zero)  ", flat(rules.reaction_mask(pluss::series::make({{0.0, 0.0, 1.0, 0.0, 0.0}}).to(pluss::ScalarType::Float64))));
}
