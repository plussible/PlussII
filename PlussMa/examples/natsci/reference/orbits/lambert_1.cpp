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
  const double km = 1000.0;
  const auto m = ScalarQuantity<astro::GravParam>::from_si(398600.4418 * km * km * km);
  const auto r = astro::lambert(length(pluss::make_series({5000.0 * km, 10000.0 * km, 2100.0 * km})), length(pluss::make_series({-14600.0 * km, 2500.0 * km, 7000.0 * km})), ScalarQuantity<common::Time>::from_si(3600.0), m);
  out.writeln("depart (km/s) =", flat(r.depart.si_value().div(km)), " arrive (km/s) =", flat(r.arrive.si_value().div(km)));
  out.writeln("converged =", flat(r.converged.to(pluss::ScalarType::Float64)), " steps =", r.steps);
}
