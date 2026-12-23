#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace muscle = biology::biomechanics::muscle;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // tendon slack length trades fiber length against tendon length at the same total length: 0.15 m, 0.20 m and 0.25 m, total 0.32 m, full activation
  const auto length = vec({0.32, 0.32, 0.32});
  const auto activation = vec({1.0, 1.0, 1.0});
  muscle::Params p; p.max_isometric_force = 1000.0; p.optimal_fiber_length = 0.10;
  p.tendon_slack_length = vec({0.15, 0.20, 0.25});
  const auto eq = muscle::isometric_equilibrium(activation, length, p);
  out.writeln("tendon slack length (m)   ", flat(vec({0.15, 0.20, 0.25})));
  out.writeln("force (N)                 ", flat(eq.force));
  out.writeln("fiber length / optimal    ", flat(eq.norm_fiber_length));
  out.writeln("tendon length (m)         ", flat(eq.tendon_length));
}
