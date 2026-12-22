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
  const auto e = astro::make_elem(length(pluss::make_series({1.0e7, 1.0e7, 1.0e7})), number(pluss::make_series({0.1, 0.5, 0.9})), number(pluss::make_series({0.2, 0.2, 0.2})), number(pluss::make_series({0.0, 0.0, 0.0})), number(pluss::make_series({0.0, 0.0, 0.0})), number(pluss::make_series({0.0, 0.0, 0.0})));
  const auto half = ScalarQuantity<common::Time>::from_si(flat(astro::period(e, mu).si_value())[0] / 2.0);
  const auto next = astro::advance(e, half, mu).elements;
  out.writeln("nu - pi =", flat(next.phase().si_value().sub(std::numbers::pi)));
}
