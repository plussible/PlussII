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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // lengths are in units of the optimal fiber length: 0.12 m of fiber is 1.2, not 0.12
  out.writeln("active force at 0.12 (metres by mistake) = ", flat(muscle::active_force_length(vec({0.12}))), ", at 1.2 (normalised) = ", flat(muscle::active_force_length(vec({1.2}))));
  // beyond the maximum shortening speed the force factor is clamped at zero
  out.writeln("force-velocity at -1, -1.5, -3 = ", flat(muscle::force_velocity(vec({-1.0, -1.5, -3.0}))));
}
