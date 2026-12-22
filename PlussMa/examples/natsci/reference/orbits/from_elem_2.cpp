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
  const double a = 1.2e7, e = 0.4, nu = 1.1;
  const auto el = astro::make_elem(length(pluss::make_series({a})), number(pluss::make_series({e})), number(pluss::make_series({0.9})), number(pluss::make_series({2.0})), number(pluss::make_series({0.7})), number(pluss::make_series({nu})));
  const auto s = astro::from_elem(el, mu);
  out.writeln("distance (km) =", flat(s.position().si_value().norm(2.0, -1, false).div(1000.0)), " p / (1 + e cos nu) (km) =", a * (1.0 - e * e) / (1.0 + e * std::cos(nu)) / 1000.0);
}
