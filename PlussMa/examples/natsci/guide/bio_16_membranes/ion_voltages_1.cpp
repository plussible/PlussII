#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace membrane = biology::biophysics::membrane;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // the voltage at which an ion is in balance (Nernst): concentrations in mM, RT/F = 26.7 mV at body temperature
  const auto outside = vec({145.0, 4.0, 110.0, 2.0});     // Na+, K+, Cl-, Ca2+
  const auto inside = vec({12.0, 140.0, 10.0, 0.0001});
  const auto valence = vec({1.0, 1.0, -1.0, 2.0});
  out.writeln("equilibrium voltages (mV) for Na, K, Cl, Ca = ", membrane::nernst(outside, inside, valence, 26.7));
}
