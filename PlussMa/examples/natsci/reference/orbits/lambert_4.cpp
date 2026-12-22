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
  out.print_defaults(PrintOptions{}.sci(3));
  const double km = 1000.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  const auto r1 = length(pluss::make_series({7000.0 * km, 0.0, 0.0}));
  const auto r2 = length(pluss::make_series({0.0, 9000.0 * km, 0.0}));
  const auto t = ScalarQuantity<common::Time>::from_si(2400.0);
  astro::LambertOptions retro;
  retro.sense = astro::OrbitSense::Retrograde;
  const auto by_option = astro::lambert(r1, r2, t, m, retro);
  const auto by_normal = astro::lambert(r1, r2, t, m, number(pluss::make_series({0.0, 0.0, -1.0})));
  out.writeln("difference of the departure velocities (m/s) =", flat(by_option.depart.si_value().sub(by_normal.depart.si_value()).norm(2.0, -1, false)));
}
