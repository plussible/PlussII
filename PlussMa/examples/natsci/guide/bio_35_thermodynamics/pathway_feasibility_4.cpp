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
  // an impossible pathway: every step is uphill by 60 kJ/mol and the concentrations are confined to a narrow window
  pathway::Pathway p;
  p.stoichiometry = mat({{-1.0, 0.0}, {1.0, -1.0}, {0.0, 1.0}});
  p.dg0 = vec({60.0, 60.0});
  p.c_min = {1e-3, 1e-3, 1e-3};
  p.c_max = {1e-2, 1e-2, 1e-2};
  const auto r = pathway::max_min_driving_force(p);
  out.writeln("MDF ", std::vector<double>{r.mdf}, "  feasible ", r.mdf > 0.0 ? "yes" : "no");
  out.writeln("driving forces ", r.driving_force);
  // wrong number of concentration bounds
  pathway::Pathway bad = p;
  bad.c_min = {1e-3, 1e-3};
  try {
    pathway::max_min_driving_force(bad);
  } catch (const pluss::Error &e) {
    out.writeln("two bounds for three compounds: ", e.message());
  }
}
