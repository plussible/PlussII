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
  const auto s = astro::make_state(length(pluss::make_series({7.0e6, 1.0e5, 2.0e5})), speed(pluss::make_series({-300.0, 7.4e3, 1.2e3})));
  const auto t = ScalarQuantity<common::Time>::from_si(1234.5);
  const auto fwd = astro::advance(s, t, mu).state;
  const auto back = astro::advance(fwd, ScalarQuantity<common::Time>::from_si(-1234.5), mu).state;
  out.writeln("position error (m) =", flat(back.position().si_value().sub(s.position().si_value()).norm(2.0, -1, false)));
}
