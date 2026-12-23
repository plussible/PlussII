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
  pathway::Pathway p;
  p.stoichiometry = mat({{-1.0, 0.0, 0.0}, {1.0, -1.0, 0.0}, {0.0, 1.0, -1.0}, {0.0, 0.0, 1.0}});
  p.c_min = {1e-6, 1e-6, 1e-6, 1e-6};
  p.c_max = {1e-2, 1e-2, 1e-2, 1e-2};
  // make the middle step harder and harder: its standard energy rises from 0 to 40 kJ/mol
  for (double middle : {0.0, 10.0, 20.0, 30.0, 40.0}) {
    p.dg0 = vec({-5.0, middle, -20.0});
    const auto r = pathway::max_min_driving_force(p);
    out.writeln("middle step ", std::vector<double>{middle}, " kJ/mol   MDF ", std::vector<double>{r.mdf}, "   shadow prices ", r.shadow_price);
  }
}
