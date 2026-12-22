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
  const auto s = astro::make_state(length(pluss::make_series({6.578e6, 0.0, 0.0})), speed(pluss::make_series({0.0, 10.2e3, 0.0})));
  const auto e = astro::to_elem(s, mu);
  const double half = flat(astro::period(e, mu).si_value())[0] / 2.0;
  const auto later = astro::advance(s, ScalarQuantity<common::Time>::from_si(half), mu).state;
  out.writeln("apoapsis (km) =", flat(astro::apo(e).si_value().div(1000.0)), " distance at half a period (km) =", flat(later.position().si_value().norm(2.0, -1, false).div(1000.0)));
}
