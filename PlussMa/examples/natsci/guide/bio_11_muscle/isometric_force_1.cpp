#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace muscle = biology::biomechanics::muscle;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // a muscle that can produce 1000 N, with 0.10 m optimal fibers and a 0.20 m tendon at rest
  muscle::Params muscle_params;
  muscle_params.max_isometric_force = 1000.0;
  muscle_params.optimal_fiber_length = 0.10;
  muscle_params.tendon_slack_length = 0.20;
  // muscle-tendon lengths from 0.28 m to 0.34 m, at three activations: 20%, 50% and 100%
  const auto length = vec({0.28, 0.29, 0.30, 0.31, 0.32, 0.33, 0.34});
  out.writeln("muscle-tendon length (m)   ", flat(length));
  for (double a : {0.2, 0.5, 1.0}) {
    const auto activation = length.mul(0.0).add(a);
    const auto eq = muscle::isometric_equilibrium(activation, length, muscle_params);
    out.writeln("force (N), activation ", a, "  ", flat(eq.force));
  }
  const auto full = muscle::isometric_equilibrium(length.mul(0.0).add(1.0), length, muscle_params);
  out.writeln("fiber length / optimal, full activation ", flat(full.norm_fiber_length));
  out.writeln("tendon length (m), full activation      ", flat(full.tendon_length));
}
