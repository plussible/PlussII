#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace enzymes = biology::systems::enzymes;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the quasi-steady-state closed form assumes little enzyme. Compare it with the full mass-action model as the enzyme amount rises
  const double k1 = 10.0, k_minus = 5.0, kcat = 5.0, s0 = 2.0, km = (k_minus + kcat) / k1;
  for (double e0 : {0.02, 0.1, 0.4}) {
    const auto y0 = vec({s0, e0, 0.0, 0.0});
    const auto y = flat(dynamics::simulate(enzymes::mass_action_rates(k1, k_minus, kcat), y0, 0.0, 4.0, 4000));
    const auto closed = flat(enzymes::integrated_michaelis_menten(vec({4.0}), s0, kcat * e0, km))[0];
    out.writeln("enzyme ", e0, ": substrate at t = 4: mass action (free + bound) = ", y[0] + y[2], ", closed form = ", closed);
  }
}
