#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace astro = natsci::physics::astro;
namespace common = natsci::common;
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const double km = 1000.0, deg = std::numbers::pi / 180.0;
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  // the state vector used by Vallado for a highly eccentric orbit: position and velocity in km and km/s
  const auto state = astro::make_state(common::SeriesQuantity<common::Length>::from_si(pluss::series::make({6524.834 * km, 6862.875 * km, 6448.296 * km})),
                                       common::SeriesQuantity<common::Speed>::from_si(pluss::series::make({4.901327 * km, 5.533756 * km, -1.976341 * km})));
  const auto e = astro::to_elem(state, mu);
  out.writeln("semi-major axis (km) = ", flat(e.axis().si_value().div(km)));
  out.writeln("eccentricity         = ", flat(e.ecc().si_value()));
  out.writeln("inclination (deg)    = ", flat(e.tilt().si_value().div(deg)));
  out.writeln("node longitude (deg) = ", flat(e.node().si_value().div(deg)));
  out.writeln("periapsis angle (deg) = ", flat(e.peri().si_value().div(deg)));
  out.writeln("true anomaly (deg)   = ", flat(e.phase().si_value().div(deg)));
  // and back: the elements rebuild the same position
  const auto back = astro::from_elem(e, mu);
  out.writeln("position error after the round trip (m) = ", flat(back.position().si_value().sub(state.position().si_value()).norm(2.0, -1, false)));
  out.writeln("closest and farthest distance (km) = ", flat(astro::peri(e).si_value().div(km)), " and ", flat(astro::apo(e).si_value().div(km)));
}
