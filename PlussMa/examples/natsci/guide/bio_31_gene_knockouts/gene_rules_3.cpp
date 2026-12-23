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
  // the rule grammar: "and", "or", parentheses and the symbols & && | ||, any capitalisation; "and" binds tighter than "or"
  const metabolism::GeneRules rules({"a & b", "a && (b || c)", "a AND b OR c", "(a or b) and c", "a | b and c"}, {"a", "b", "c"});
  out.writeln("genes ", std::vector<double>{static_cast<double>(rules.gene_count())});
  // all eight combinations of three genes present/absent
  std::vector<double> rows;
  for (int bits = 0; bits < 8; ++bits)
    for (int g = 0; g < 3; ++g) rows.push_back((bits >> g) & 1 ? 1.0 : 0.0);
  const auto present = pluss::make_series(rows, {8, 3}).to(pluss::ScalarType::Float64);
  const auto active = rules.active(present);
  for (int bits = 0; bits < 8; ++bits)
    out.writeln("a,b,c present = ", std::vector<double>{static_cast<double>(bits & 1), static_cast<double>((bits >> 1) & 1), static_cast<double>((bits >> 2) & 1)}, "  active reactions ", flat(active.select(0, bits)));
}
