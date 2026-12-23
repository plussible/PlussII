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
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // muscles that differ only in pennation angle (0, 20 and 40 degrees at the optimal length): isometric force at full activation over five lengths
  const auto length = vec({0.27, 0.29, 0.31, 0.33, 0.35});
  out.writeln("muscle-tendon length (m)  ", flat(length));
  for (double degrees : {0.0, 20.0, 40.0}) {
    muscle::Params p; p.max_isometric_force = 1000.0; p.optimal_fiber_length = 0.10; p.tendon_slack_length = 0.20;
    p.pennation_at_optimal = degrees * 3.141592653589793 / 180.0;
    const auto eq = muscle::isometric_equilibrium(length.mul(0.0).add(1.0), length, p);
    out.writeln("pennation ", degrees, " deg: force (N) ", flat(eq.force));
  }
}
