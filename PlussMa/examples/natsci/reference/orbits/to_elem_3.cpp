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
  const auto s = astro::make_state(length(pluss::make_series({7000000.0, 100000.0, 200000.0, 9000000.0, -3000000.0, 1000000.0, 20000000.0, 5000000.0, -4000000.0}).reshape({3, 3})), speed(pluss::make_series({-300.0, 7400.0, 1200.0, 1000.0, 5000.0, -2000.0, -1500.0, 3000.0, 1000.0}).reshape({3, 3})));
  const auto back = astro::from_elem(astro::to_elem(s, mu), mu);
  out.writeln("position error (m) =", flat(back.position().si_value().sub(s.position().si_value()).norm(2.0, -1, false)));
  out.writeln("velocity error (m/s) =", flat(back.velocity().si_value().sub(s.velocity().si_value()).norm(2.0, -1, false)));
}
