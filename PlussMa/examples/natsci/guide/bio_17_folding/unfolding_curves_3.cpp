#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace folding = biology::biophysics::protein_folding;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // thermal stability: dG(T) of unfolding from the melting temperature, the enthalpy there and the heat-capacity change
  folding::Thermal p; p.dh_m = 100.0; p.tm = 340.0; p.dcp = 1.5;
  const auto t = vec({260.0, 280.0, 300.0, 320.0, 340.0, 360.0});
  out.writeln("temperature (K)                    ", flat(t));
  out.writeln("enthalpy of unfolding (kcal/mol)   ", flat(folding::thermal_enthalpy(t, p)));
  out.writeln("free energy of unfolding (kcal/mol) ", flat(folding::thermal_gibbs(t, p)));
  // the protein is most stable where dG is largest; scan a fine grid
  const auto grid = pluss::series::arange(0, 201, 1, pluss::ScalarType::Float64).mul(0.5).add(250.0);
  const auto g = flat(folding::thermal_gibbs(grid, p));
  const auto best = std::max_element(g.begin(), g.end()) - g.begin();
  out.writeln("maximum stability ", g[best], " kcal/mol at ", flat(grid)[best], " K");
}
