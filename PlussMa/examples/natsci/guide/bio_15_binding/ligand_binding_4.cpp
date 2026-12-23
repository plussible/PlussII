#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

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
  // every total must be positive
  try { out.writeln("zero second ligand: ", flat(binding::competitive(vec({1.0}), vec({2.0, 0.0}).reshape({1, 2}), vec({1.0, 10.0})).occupancy)); }
  catch (const pluss::Error &e) { out.writeln("zero second ligand: ", e.message()); }
  // the number of dissociation constants must match the number of ligands
  try { out.writeln("two ligands, three Kd: ", flat(binding::competitive(vec({1.0}), vec({2.0, 1.0}).reshape({1, 2}), vec({1.0, 10.0, 5.0})).occupancy)); }
  catch (const pluss::Error &e) { out.writeln("two ligands, three Kd: ", e.message()); }
  // a hyperbola is only right when the receptor is much smaller than Kd: at 100 times Kd the error is large
  const auto exact = binding::receptor_ligand(vec({100.0}), vec({100.0}), 1.0);
  out.writeln("receptor 100 Kd, ligand 100 Kd: exact bound fraction ", flat(exact.div(100.0)), ", hyperbola ", 100.0 / 101.0);
}
