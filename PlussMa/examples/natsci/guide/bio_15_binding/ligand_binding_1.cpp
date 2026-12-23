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

namespace binding = systems::binding;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // how much receptor is bound when the ligand is not in great excess? The exact quadratic solution, for a receptor total of 1 and Kd = 1, over a range of ligand totals
  const auto ligand = vec({0.1, 0.5, 1.0, 2.0, 5.0, 20.0});
  const auto bound = systems::binding::receptor_ligand(vec({1.0, 1.0, 1.0, 1.0, 1.0, 1.0}), ligand, 1.0);
  out.writeln("total ligand                  ", flat(ligand));
  out.writeln("fraction of receptor bound    ", flat(bound));
  // the simple hyperbola L / (Kd + L) overestimates binding because it ignores the ligand used up
  out.writeln("hyperbola ignoring depletion  ", flat(ligand.div(ligand.add(1.0))));
}
