#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace ec = pluss::ma::natsci::common::electrochem;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // reaction Gibbs energies in kJ/mol for 2-electron cells: Daniell cell (-212.3), hydrogen-oxygen to liquid water (-237.1)
  const auto dg = vec({-212.3e3, -237.1e3, -150.0e3});
  const auto e0 = ec::standard_cell_potential(dg, 2.0);
  out.writeln("standard cell potential (V)  ", flat(e0));
  // a cell with E0 = 1.10 V, n = 2, at 298.15 K, run from the Nernst equation to equilibrium
  const auto q = vec({1e-4, 1e-2, 1.0, 1e2, 1e4});
  const auto e = ec::nernst(vec({1.10, 1.10, 1.10, 1.10, 1.10}), vec({298.15, 298.15, 298.15, 298.15, 298.15}), 2.0, q);
  out.writeln("Q                       ", flat(q));
  out.writeln("cell potential (V)      ", flat(e));
  // the equilibrium constant follows from E0: ln K = n F E0 / (R T)
  const double lnk = 2.0 * ec::faraday() * 1.10 / (ec::gas_constant() * 298.15);
  out.writeln("log10 K for E0 = 1.10 V = ", std::vector<double>{lnk / std::log(10.0)});
}
