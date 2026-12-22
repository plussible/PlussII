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
  const auto s = astro::make_state(length(pluss::make_series({6.578e6, 0.0, 0.0})), speed(pluss::make_series({0.0, 10.2e3, 0.0})));
  const double period = flat(astro::period(astro::to_elem(s, mu), mu).si_value())[0];
  const auto r = astro::advance(s, ScalarQuantity<common::Time>::from_si(period), mu);
  out.writeln("period (h) =", period / 3600.0, " distance from the start after one period (m) =", flat(r.state.position().si_value().sub(s.position().si_value()).norm(2.0, -1, false)));
  out.writeln("energy change (J/kg) =", flat(astro::energy(r.state, mu).si_value().sub(astro::energy(s, mu).si_value())), " steps =", r.steps);
}
