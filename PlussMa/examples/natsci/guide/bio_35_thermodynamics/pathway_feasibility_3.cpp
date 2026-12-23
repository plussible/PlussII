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
  p.dg0 = vec({-5.0, 10.0, -20.0});
  p.c_min = {1e-6, 1e-6, 1e-6, 1e-6};
  p.c_max = {1e-2, 1e-2, 1e-2, 1e-2};
  const auto free = pathway::max_min_driving_force(p);
  // fix the ratio of the first to the last compound, like an ATP/ADP ratio that the cell holds constant: [A]/[D] = 0.001, then 1000
  for (double ratio : {1000.0, 1.0, 0.001}) {
    pathway::Pathway q = p;
    q.ratios.push_back({0, 3, ratio});
    const auto r = pathway::max_min_driving_force(q);
    out.writeln("[A]/[D] fixed at ", std::vector<double>{ratio}, "   MDF ", std::vector<double>{r.mdf}, "  driving forces ", r.driving_force);
  }
  out.writeln("with no ratio the MDF is ", std::vector<double>{free.mdf});
}
