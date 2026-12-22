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
  out.print_defaults(PrintOptions{}.fixed(3));
  const double a = 1.0e7, e = 0.3, zero = 0.0;
  const auto el = astro::make_elem(length(pluss::make_series({a})), number(pluss::make_series({e})), number(pluss::make_series({zero})), number(pluss::make_series({zero})), number(pluss::make_series({zero})), number(pluss::make_series({zero})));
  const auto s = astro::from_elem(el, mu);
  out.writeln("position (km) =", flat(s.position().si_value().div(1000.0)), " a(1 - e) (km) =", a * (1.0 - e) / 1000.0);
  out.writeln("speed (m/s) =", flat(s.velocity().si_value()), " vis-viva =", std::sqrt(3.986004418e14 * (2.0 / (a * (1.0 - e)) - 1.0 / a)));
}
