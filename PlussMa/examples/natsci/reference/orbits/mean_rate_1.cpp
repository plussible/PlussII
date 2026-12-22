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
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto e = astro::make_elem(length(pluss::make_series({7.0e6})), number(pluss::make_series({0.1})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})), number(pluss::make_series({0.0})));
  const auto n = astro::mean_rate(e, mu).si_value();
  out.writeln("n (rad/s) =", flat(n), " 2 pi / n (s) =", flat(n.reciprocal().mul(2.0 * std::numbers::pi)), " period (s) =", flat(astro::period(e, mu).si_value()));
}
