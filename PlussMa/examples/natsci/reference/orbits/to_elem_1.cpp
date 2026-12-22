#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>

namespace astro = pluss::subsp::natsci::physics::astro;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto number = [](const pluss::Series &s) { return SeriesQuantity<common::Dimensionless>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto mu = ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);  // the Earth, in m^3/s^2
  out.print_defaults(PrintOptions{}.fixed(4));
  const double km = 1000.0, deg = std::numbers::pi / 180.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  const auto s = astro::make_state(length(pluss::make_series({6524.834 * km, 6862.875 * km, 6448.296 * km})), speed(pluss::make_series({4.901327 * km, 5.533756 * km, -1.976341 * km})));
  const auto e = astro::to_elem(s, m);
  out.writeln("axis (km) =", flat(e.axis().si_value().div(km)), " ecc =", flat(e.ecc().si_value()));
  out.writeln("angles (deg): inclination", flat(e.tilt().si_value().div(deg)), " node", flat(e.node().si_value().div(deg)), " periapsis", flat(e.peri().si_value().div(deg)), " anomaly", flat(e.phase().si_value().div(deg)));
}
