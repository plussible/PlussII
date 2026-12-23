#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace astro = natsci::physics::astro;
namespace common = natsci::common;

static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const double km = 1000.0;
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);   // Earth, m^3/s^2

  // a satellite 7000 km from the centre of the Earth, moving at 7.5 km/s mostly sideways
  const auto start = astro::make_state(
      common::SeriesQuantity<common::Length>::from_si(pluss::series::make({7000.0 * km, 0.0, 0.0})),
      common::SeriesQuantity<common::Speed>::from_si(pluss::series::make({0.0, 7.5 * km, 1.0 * km})));

  const auto elements = astro::to_elem(start, mu);
  out.writeln("semi-major axis (km)  = ", flat(elements.axis().si_value().div(km)));
  out.writeln("eccentricity          = ", flat(elements.ecc().si_value()));
  out.writeln("inclination (deg)     = ", flat(elements.tilt().si_value().mul(180.0 / 3.141592653589793)));
  out.writeln("period (min)          = ", flat(astro::period(elements, mu).si_value().div(60.0)));
  out.writeln("closest approach (km) = ", flat(astro::peri(elements).si_value().div(km)));
  out.writeln("farthest point (km)   = ", flat(astro::apo(elements).si_value().div(km)));
  out.writeln("energy (MJ/kg)        = ", flat(astro::energy(start, mu).si_value().div(1e6)));

  // fly the satellite for a quarter, half and one full period
  const double period = flat(astro::period(elements, mu).si_value())[0];
  for (double fraction : {0.25, 0.5, 1.0}) {
    const auto later = astro::advance(start, common::ScalarQuantity<common::Time>::from_si(period * fraction), mu);
    const auto radius = later.state.position().si_value().norm(2.0, -1, false);
    out.writeln(fraction, " of a period: distance (km) = ", flat(radius.div(km)),
                ", energy (MJ/kg) = ", flat(astro::energy(later.state, mu).si_value().div(1e6)));
  }
  const auto round = astro::advance(start, common::ScalarQuantity<common::Time>::from_si(period), mu);
  out.writeln("distance from the start after one period (m) = ", flat(round.state.position().si_value().sub(start.position().si_value()).norm(2.0, -1, false)));
}
