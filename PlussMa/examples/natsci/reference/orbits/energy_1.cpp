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
  out.print_defaults(PrintOptions{}.fixed(5));
  const double r = 7.0e6, v = std::sqrt(3.986004418e14 / r);
  const auto s = astro::make_state(length(pluss::make_series({r, 0.0, 0.0})), speed(pluss::make_series({0.0, v, 0.0})));
  out.writeln("energy (MJ/kg) =", flat(astro::energy(s, mu).si_value().div(1.0e6)), " -mu / (2 r) =", -3.986004418e14 / (2.0 * r) / 1.0e6);
}
