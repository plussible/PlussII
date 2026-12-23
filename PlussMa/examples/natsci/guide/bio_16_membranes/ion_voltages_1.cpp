#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace membrane = biology::biophysics::membrane;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // the voltage at which an ion is in balance (Nernst): concentrations in mM, RT/F = 26.7 mV at body temperature
  const auto outside = vec({145.0, 4.0, 110.0, 2.0});     // Na+, K+, Cl-, Ca2+
  const auto inside = vec({12.0, 140.0, 10.0, 0.0001});
  const auto valence = std::vector<double>{1.0, 1.0, -1.0, 2.0};
  std::vector<double> e;
  for (int i = 0; i < 4; ++i) e.push_back(flat(membrane::nernst(outside.select(0, i), inside.select(0, i), valence[i], 26.7))[0]);
  out.writeln("equilibrium voltages (mV) for Na, K, Cl, Ca = ", e);
}
