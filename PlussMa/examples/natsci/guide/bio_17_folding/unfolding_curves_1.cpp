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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // chemical unfolding of a two-state protein: free energy of unfolding dG = m (d50 - [denaturant]), m = 2 kcal/mol/M, midpoint 3 M, at 25 C
  const double rt = (0.0019872 * 298.15);
  const auto d = vec({0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0});
  out.writeln("denaturant (M)           ", flat(d));
  out.writeln("free energy of unfolding (kcal/mol) ", flat(folding::unfolding_free_energy(d, 2.0, 3.0)));
  out.writeln("fraction unfolded        ", flat(folding::two_state_fraction_unfolded(d, 2.0, 3.0, rt)));
}
