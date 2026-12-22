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
  const double period = flat(astro::period(astro::to_elem(s, mu), mu).si_value())[0];
  const auto later = astro::advance(s, ScalarQuantity<common::Time>::from_si(period / 3.0), mu).state;
  out.writeln("change of h (m^2/s) =", flat(astro::ang_mom(later).si_value().sub(astro::ang_mom(s).si_value())));
}
