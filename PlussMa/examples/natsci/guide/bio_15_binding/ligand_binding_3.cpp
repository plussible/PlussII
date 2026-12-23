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
  // cooperative binding to a four-site protein (hemoglobin-like): MWC with n = 4 against four independent sites
  const auto ligand = vec({0.1, 0.5, 1.0, 2.0, 5.0, 10.0, 30.0});
  out.writeln("ligand                       ", flat(ligand));
  out.writeln("MWC, L = 1000, c = 0.01, n=4 ", flat(binding::mwc(ligand, 1.0, 0.01, 1000.0, 4)));
  out.writeln("independent sites (L = 0)    ", flat(binding::mwc(ligand, 1.0, 0.01, 0.0, 4)));
  // the Adair equation with cumulative constants beta_k: ln beta for 4 sites, receptor 1e-3 and the same ligand totals
  const auto ln_beta = vec({std::log(4.0), std::log(6.0 * 4.0), std::log(4.0 * 80.0), std::log(2000.0)});
  out.writeln("Adair mean occupancy         ", flat(binding::adair(vec({1e-3, 1e-3, 1e-3, 1e-3, 1e-3, 1e-3, 1e-3}), ligand, ln_beta.unsqueeze(0).expand({7, 4}).contiguous())));
}
