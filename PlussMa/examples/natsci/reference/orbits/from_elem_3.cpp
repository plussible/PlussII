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
  out.print_defaults(PrintOptions{}.fixed(2));
  const double a = -2.0e7;
  const auto el = astro::make_elem(length(pluss::make_series({a})), number(pluss::make_series({1.8})), number(pluss::make_series({0.2})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.5})));
  const auto s = astro::from_elem(el, mu);
  out.writeln("specific energy (J/kg) =", flat(astro::energy(s, mu).si_value()), " -mu / (2 a) =", -3.986004418e14 / (2.0 * a));
}
