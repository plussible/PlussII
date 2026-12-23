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
  // a spectroscopic signal follows the populations: native baseline 10 - 0.5 x, unfolded baseline 2 + 0.1 x
  const double rt = (0.0019872 * 298.15);
  const auto d = vec({0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0});
  out.writeln("signal  ", flat(folding::two_state_signal(d, 10.0, -0.5, 2.0, 0.1, 2.0, 3.0, rt)));
  // a stiffer transition (larger m-value) is sharper: the fraction unfolded for m = 1, 2, 4
  for (double m : {1.0, 2.0, 4.0}) out.writeln("m = ", m, ": fraction unfolded ", flat(folding::two_state_fraction_unfolded(d, m, 3.0, rt)));
}
