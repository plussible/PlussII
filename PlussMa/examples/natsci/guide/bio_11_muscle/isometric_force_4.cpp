#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace muscle = biology::biomechanics::muscle;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  muscle::Params p; p.max_isometric_force = 1000.0; p.optimal_fiber_length = 0.10; p.tendon_slack_length = 0.20;
  const auto length = vec({0.31, 0.31, 0.31});
  // activation is a fraction between 0 and 1: 50 (percent) is rejected, 0.5 is half
  try { out.writeln("activation 50: ", flat(muscle::isometric_equilibrium(vec({50.0}), vec({0.31}), p).force)); }
  catch (const pluss::Error &e) { out.writeln("activation 50: ", e.message()); }
  out.writeln("activation 0.5: ", flat(muscle::isometric_equilibrium(vec({0.5}), vec({0.31}), p).force), " N");
  // the length is the whole muscle-tendon unit in metres: 31 (centimetres by mistake) leaves the fibers absurdly long and the force is only the passive pull
  out.writeln("force at 0.31 m and at 31 (cm by mistake): ", flat(muscle::isometric_equilibrium(vec({1.0, 1.0}), vec({0.31, 31.0}), p).force), " N");
}
