#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace muscle = biology::biomechanics::muscle;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the curves can be inverted: the fiber velocity that produces a given force multiplier, and the tendon length that carries a given force
  const auto velocity = vec({-0.8, -0.4, 0.0, 0.4, 0.8});
  const auto multiplier = muscle::force_velocity(velocity);
  out.writeln("velocity                 ", velocity);
  out.writeln("force multiplier         ", multiplier);
  out.writeln("recovered velocity       ", muscle::force_velocity_inverse(multiplier));
  const auto force = vec({0.0, 0.25, 0.5, 1.0});
  const auto length = muscle::tendon_length_from_force(force);
  out.writeln("tendon force             ", force);
  out.writeln("tendon length            ", length);
  out.writeln("force from that length   ", muscle::tendon_force_length(length));
}
