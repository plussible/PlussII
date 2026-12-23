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
  // delayed logistic growth (Hutchinson): growth responds to the density tau ago. With r = 1 the steady state loses stability at tau = pi / (2 r)
  const double r = 1.0;
  out.writeln("critical delay pi / (2 r) = ", delay::hutchinson_critical_delay(r));
  for (double tau : {0.5, 1.2, 2.0, 3.0}) {
    const auto f = [&](const pluss::Series &n, const pluss::Series &nd) { return delay::hutchinson_rate(n, nd, r, 1.0); };
    const auto history = [](double) { return vec({0.5}); };
    const auto path = delay::integrate(f, history, tau, 120.0, 50);
    double lo = 1e9, hi = -1e9;
    for (std::size_t i = path.states.size() * 2 / 3; i < path.states.size(); ++i) { const double x = flat(path.states[i])[0]; lo = std::min(lo, x); hi = std::max(hi, x); }
    out.writeln("delay ", tau, ": density over the last third of the run ranges over [", lo, ", ", hi, "]");
  }
}
