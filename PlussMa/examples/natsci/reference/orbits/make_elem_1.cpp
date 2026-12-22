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
  const auto e = astro::make_elem(length(pluss::make_series({4.2164e7})), number(pluss::make_series({0.001})), number(pluss::make_series({0.05})), number(pluss::make_series({1.0})), number(pluss::make_series({2.0})), number(pluss::make_series({0.5})));
  out.writeln("axis (km) =", flat(e.axis().si_value().div(1000.0)), " ecc =", flat(e.ecc().si_value()), " tilt =", flat(e.tilt().si_value()), " phase =", flat(e.phase().si_value()), " shape =", e.batch_shape());
}
