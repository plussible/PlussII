#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace neuro = biology::neuroscience;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // FitzHugh-Nagumo: below a first threshold current the neuron rests, between the two Hopf currents it oscillates, above the second it rests again
  const auto hopf = neuro::fitzhugh_nagumo_hopf_currents(0.7, 0.8, 0.08, vec({0.0}));
  out.writeln("Hopf currents = ", flat(hopf));
  for (double current : {0.0, 0.5, 1.0, 2.0}) {
    const auto rate = [&](const pluss::Series &s) { return neuro::fitzhugh_nagumo_rate(s, current); };
    auto s = vec({-1.0, 1.0});
    s = dynamics::simulate(rate, s, 0.0, 200.0, 8000);      // let the transient pass
    double lo = 1e9, hi = -1e9;
    for (int k = 0; k < 100; ++k) { s = dynamics::simulate(rate, s, 0.0, 1.0, 50); const double v = flat(s)[0]; lo = std::min(lo, v); hi = std::max(hi, v); }
    out.writeln("current ", current, ": voltage range over the next 100 time units = [", lo, ", ", hi, "]");
  }
}
