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
  const auto e = astro::make_elem(length(pluss::make_series({1.0e7, 1.0e7, 1.0e7})), number(pluss::make_series({0.0, 0.5, 0.9})), number(pluss::make_series({0.0, 0.0, 0.0})), number(pluss::make_series({0.0, 0.0, 0.0})), number(pluss::make_series({0.0, 0.0, 0.0})), number(pluss::make_series({0.0, 0.0, 0.0})));
  out.writeln("peri + apo (km) =", astro::peri(e).si_value().add(astro::apo(e).si_value()).div(1000.0).items<double>(), " 2 a = 20000");
}
