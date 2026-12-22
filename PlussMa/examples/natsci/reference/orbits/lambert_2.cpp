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
  out.print_defaults(PrintOptions{}.sci(6));
  const double km = 1000.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  const auto r1 = length(pluss::make_series({5000.0 * km, 10000.0 * km, 2100.0 * km}));
  const auto r2 = length(pluss::make_series({-14600.0 * km, 2500.0 * km, 7000.0 * km}));
  const auto t = ScalarQuantity<common::Time>::from_si(3600.0);
  const auto l = astro::lambert(r1, r2, t, m);
  const auto arrived = astro::advance(astro::make_state(r1, l.depart), t, m).state;
  out.writeln("miss distance (m) =", flat(arrived.position().si_value().sub(r2.si_value()).norm(2.0, -1, false)), " arrival velocity error (m/s) =", flat(arrived.velocity().si_value().sub(l.arrive.si_value()).norm(2.0, -1, false)));
}
