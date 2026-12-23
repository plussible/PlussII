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
  // malformed rules and mismatched inputs are rejected
  try {
    metabolism::GeneRules bad({"g1 and"});
  } catch (const pluss::Error &e) {
    out.writeln("incomplete rule: ", e.message());
  }
  try {
    metabolism::GeneRules bad({"g1 g2"});
  } catch (const pluss::Error &e) {
    out.writeln("two genes with no operator: ", e.message());
  }
  const auto net = bypass();
  const metabolism::GeneRules short_rules({"g1", "g2"});
  try {
    metabolism::single_gene_knockouts(net, short_rules, vec({0.0, 0.0, 0.0, 0.0, 1.0}));
  } catch (const pluss::Error &e) {
    out.writeln("rules for two of five reactions: ", e.message());
  }
  const metabolism::GeneRules rules({"g1", "g2", "g3 and g4", "g3 or g5", ""});
  try {
    rules.active(pluss::series::make({{1.0, 1.0, 1.0}}).to(pluss::ScalarType::Float64));
  } catch (const pluss::Error &e) {
    out.writeln("three genes given for five: ", e.message());
  }
}
