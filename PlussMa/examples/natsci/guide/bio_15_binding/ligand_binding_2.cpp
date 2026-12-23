#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // two ligands compete for one receptor, with Kd 1 and 10: total receptor 1, ligand 1 at 2 and ligand 2 at 0.5, 5 and 20 (every total must be positive)
  for (double second : {0.5, 5.0, 20.0}) {
    const auto r = systems::binding::competitive(vec({1.0}), vec({2.0, second}).reshape({1, 2}), vec({1.0, 10.0}));
    out.writeln("second ligand total ", second, ": occupancy by each = ", flat(r.occupancy), ", free receptor = ", flat(r.free_receptor), ", free ligands = ", flat(r.free_ligand));
  }
}
