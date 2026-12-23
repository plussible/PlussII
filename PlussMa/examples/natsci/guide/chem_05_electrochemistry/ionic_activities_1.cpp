#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // ionic strength of 0.01 mol/kg NaCl (charges +1, -1) and of 0.01 mol/kg CaCl2 (charges +2, -1, molalities 0.01 and 0.02)
  out.writeln("I(NaCl 0.01 m)  ", flat(ec::ionic_strength(vec({0.01, 0.01}), vec({1.0, -1.0}))));
  out.writeln("I(CaCl2 0.01 m) ", flat(ec::ionic_strength(vec({0.01, 0.02}), vec({2.0, -1.0}))));
  // a mixed solution on a leading axis: three solutions of NaCl + Na2SO4 (species Na+, Cl-, SO4 2-)
  const auto m = pluss::series::make({{0.1, 0.1, 0.0}, {0.1, 0.0, 0.05}, {0.2, 0.1, 0.05}}).to(pluss::ScalarType::Float64);
  out.writeln("I for three mixtures ", flat(ec::ionic_strength(m, vec({1.0, -1.0, -2.0}))));
}
