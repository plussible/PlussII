#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace mechanics = natsci::physics::mechanics;
namespace common = natsci::common;
static pluss::Series vec(std::vector<double> v, std::vector<std::int64_t> shape = {}) { auto s = shape.empty() ? pluss::series::make(v) : pluss::series::make(v, shape); return s.to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
using Mass = common::SeriesQuantity<common::Mass>;
using Len = common::SeriesQuantity<common::Length>;
using Spd = common::SeriesQuantity<common::Speed>;
// the figure-eight orbit of three equal masses, in units where G = 1 and every mass is 1
static mechanics::Bodies figure_eight() {
  return mechanics::make(Mass::from_si(vec({1.0, 1.0, 1.0})),
                         Len::from_si(vec({0.97000436, -0.24308753, 0.0, -0.97000436, 0.24308753, 0.0, 0.0, 0.0, 0.0}, {3, 3})),
                         Spd::from_si(vec({0.46620369, 0.43236573, 0.0, 0.46620369, 0.43236573, 0.0, -0.93240737, -0.86473146, 0.0}, {3, 3})));
}
static const auto G = common::ScalarQuantity<common::GravitationalConstant>::from_si(1.0);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  // your own force: a unit-mass particle held by a spring toward the origin, a = -omega^2 x, with omega = 2
  auto particle = mechanics::make(Mass::from_si(vec({1.0})), Len::from_si(vec({1.0, 0.0, 0.0}, {1, 3})), Spd::from_si(vec({0.0, 0.0, 0.0}, {1, 3})));
  const auto spring = [](const mechanics::Bodies &b) {
    return common::SeriesQuantity<common::Acceleration>::from_si(b.position().si_value().mul(-4.0));
  };
  const auto dt = common::ScalarQuantity<common::Time>::from_si(0.001);
  const double e0 = flat(mechanics::kinetic_energy(particle).si_value())[0] + 0.5 * 4.0 * 1.0;
  // after a quarter period, pi/4, the particle has reached the centre moving at speed omega
  for (int i = 0; i < 785; ++i) particle = mechanics::leapfrog(particle, dt, spring);
  out.writeln("position after 0.785 = ", flat(particle.position().si_value()));
  out.writeln("velocity after 0.785 = ", flat(particle.velocity().si_value()));
  const double x = flat(particle.position().si_value())[0];
  out.writeln("energy: start ", e0, ", now ", flat(mechanics::total_kinetic(particle).si_value())[0] + 0.5 * 4.0 * x * x);
}
