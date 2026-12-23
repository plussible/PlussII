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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // three Sun-Earth systems at once: the Earth leaves a point 1 au from the Sun with 0.8, 1.0 and 1.5 times its circular speed
  const double au = 1.495978707e11, v0 = 29780.0;
  const auto sun_and_earth = Mass::from_si(vec({1.989e30, 5.972e24}));
  std::vector<double> x, v;
  for (double factor : {0.8, 1.0, 1.5}) {
    x.insert(x.end(), {0.0, 0.0, 0.0, au, 0.0, 0.0});
    v.insert(v.end(), {0.0, 0.0, 0.0, 0.0, factor * v0, 0.0});
  }
  auto bodies = mechanics::shift_to_center(mechanics::make(sun_and_earth, Len::from_si(vec(x, {3, 2, 3})), Spd::from_si(vec(v, {3, 2, 3}))));
  out.writeln("energy per system (J)      = ", flat(mechanics::total_energy(bodies).si_value().div(1e33)), " x 1e33");
  const auto day = common::ScalarQuantity<common::Time>::from_si(3600.0);
  for (int i = 0; i < 100 * 24; ++i) bodies = mechanics::gravity_step(bodies, day);
  const auto separation = bodies.position().si_value().select(-2, 1).sub(bodies.position().si_value().select(-2, 0)).norm(2.0, -1, false);
  out.writeln("separation after 100 days (au) = ", flat(separation.div(au)));
  out.writeln("energy per system now (J)  = ", flat(mechanics::total_energy(bodies).si_value().div(1e33)), " x 1e33");
}
