#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace thermo = biology::metabolism::thermodynamics;
namespace pathway = biology::metabolism::pathway_thermodynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the same network with an uphill conversion: Delta G0 = +30 kJ/mol. Concentrations can change the sign of Delta G, but only within their window
  for (double dg0 : {-10.0, 10.0, 30.0, 50.0}) {
    pathway::TfaNetwork net;
    net.stoichiometry = mat({{1.0, -1.0, 0.0}, {0.0, 1.0, -1.0}});
    net.dg0 = vec({0.0, dg0, 0.0});
    net.lower = {0.0, -100.0, 0.0};
    net.upper = {10.0, 100.0, 100.0};
    net.constrained = {0, 1, 0};
    net.c_min = {1e-6, 1e-6};
    net.c_max = {1e-2, 1e-2};
    net.objective = {0.0, 0.0, 1.0};
    const auto r = pathway::thermodynamic_flux_balance(net);
    out.writeln("Delta G0 = ", std::vector<double>{dg0}, " kJ/mol  biomass ", std::vector<double>{r.objective}, "  Delta G of the conversion ", std::vector<double>{r.delta_g[1]}, "  direction ", std::vector<double>{static_cast<double>(r.forward[1])});
  }
}
