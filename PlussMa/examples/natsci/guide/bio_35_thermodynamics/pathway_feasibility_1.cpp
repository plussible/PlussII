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
  // a three-step pathway A -> B -> C -> D with standard reaction energies -5, +10 and -20 kJ/mol, every concentration between 1 microM and 10 mM
  pathway::Pathway p;
  p.stoichiometry = mat({{-1.0, 0.0, 0.0}, {1.0, -1.0, 0.0}, {0.0, 1.0, -1.0}, {0.0, 0.0, 1.0}});
  p.dg0 = vec({-5.0, 10.0, -20.0});
  p.c_min = {1e-6, 1e-6, 1e-6, 1e-6};
  p.c_max = {1e-2, 1e-2, 1e-2, 1e-2};
  const auto r = pathway::max_min_driving_force(p);
  out.writeln("feasible (MDF > 0)          ", std::vector<double>{r.mdf > 0.0 ? 1.0 : 0.0});
  out.writeln("max-min driving force, kJ/mol ", std::vector<double>{r.mdf});
  out.writeln("driving force of each step    ", r.driving_force);
  out.writeln("log10 of the concentrations (M) at the optimum ", std::vector<double>{r.ln_concentration[0] / std::log(10.0), r.ln_concentration[1] / std::log(10.0), r.ln_concentration[2] / std::log(10.0), r.ln_concentration[3] / std::log(10.0)});
  out.writeln("shadow prices (bottleneck weights) ", r.shadow_price);
}
