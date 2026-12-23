#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace muscle = biology::biomechanics::muscle;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // all lengths are in units of the optimal fiber length, all forces in units of the maximum isometric force
  const auto length = vec({0.6, 0.8, 1.0, 1.2, 1.4});
  out.writeln("fiber length            ", flat(length));
  out.writeln("active force-length     ", flat(muscle::active_force_length(length)));
  out.writeln("passive force-length    ", flat(muscle::passive_force_length(length)));
  const auto velocity = vec({-1.0, -0.5, 0.0, 0.5, 1.0});
  out.writeln("fiber velocity          ", flat(velocity));
  out.writeln("force-velocity          ", flat(muscle::force_velocity(velocity)));
  const auto tendon = vec({1.00, 1.02, 1.04, 1.05});
  out.writeln("tendon length           ", flat(tendon));
  out.writeln("tendon force            ", flat(muscle::tendon_force_length(tendon)));
}
