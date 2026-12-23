#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace polymers = chemistry::polymers;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a sample: chains of length x (in monomer units) and how many there are of each
  const auto length = vec({100.0, 200.0, 400.0, 800.0});
  const auto count = vec({400.0, 300.0, 200.0, 100.0});
  const auto w = polymers::molecular_weights(length, count, 104.0);   // 104 g/mol per styrene unit
  out.writeln("number-average molar mass Mn = ", flat(w.mn));
  out.writeln("weight-average molar mass Mw = ", flat(w.mw));
  out.writeln("dispersity Mw/Mn             = ", flat(w.dispersity));

  // the chains from an ideal step-growth reaction at conversion p have the most probable distribution
  const auto p = vec({0.5, 0.9, 0.99});
  out.writeln("conversion p                  ", flat(p));
  out.writeln("Carothers degree of polymerization 1/(1-p) = ", flat(polymers::carothers_degree_of_polymerization(p)));

  // copolymerization: two monomers with reactivity ratios r1 = 0.5, r2 = 2
  const auto feed = vec({0.1, 0.3, 0.5, 0.7, 0.9});
  out.writeln("monomer 1 in the feed          ", flat(feed));
  out.writeln("monomer 1 in the copolymer     ", flat(polymers::mayo_lewis(feed, 0.5, 2.0)));
}
