#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace population = biology::population;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace delay = population::delay;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // Nicholson's blowflies: n' = -delta n + P n(t - tau) exp(-n(t - tau) / N0). The steady state is N0 ln(P / delta)
  const double death = 0.2, production = 8.0, scale = 1.0;
  out.writeln("steady state N0 ln(P / delta) = ", delay::nicholson_equilibrium(death, production, scale));
  for (double tau : {1.0, 3.0, 6.0}) {
    const auto f = [&](const pluss::Series &n, const pluss::Series &nd) { return delay::nicholson_rate(n, nd, death, production, scale); };
    const auto history = [](double) { return vec({1.0}); };
    const auto path = delay::integrate(f, history, tau, 300.0, 60);
    double lo = 1e9, hi = -1e9;
    for (std::size_t i = path.states.size() * 2 / 3; i < path.states.size(); ++i) { const double x = flat(path.states[i])[0]; lo = std::min(lo, x); hi = std::max(hi, x); }
    out.writeln("delay ", tau, ": population ranges over [", lo, ", ", hi, "]");
  }
}
