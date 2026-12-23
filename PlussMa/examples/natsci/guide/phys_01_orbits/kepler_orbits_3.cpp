#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace astro = natsci::physics::astro;
namespace common = natsci::common;
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  const double km = 1000.0;
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);
  // an eccentric orbit launched from 6578 km at 10.2 km/s: distance and speed every eighth of a period. The speed is highest at the closest point (Kepler second law).
  const auto start = astro::make_state(common::SeriesQuantity<common::Length>::from_si(pluss::series::make({6578.0 * km, 0.0, 0.0})),
                                       common::SeriesQuantity<common::Speed>::from_si(pluss::series::make({0.0, 10.2 * km, 0.0})));
  const double period = flat(astro::period(astro::to_elem(start, mu), mu).si_value())[0];
  out.writeln("period (hours) = ", period / 3600.0);
  for (int k = 0; k <= 8; k += 1) {
    const auto later = astro::advance(start, common::ScalarQuantity<common::Time>::from_si(period * k / 8.0), mu).state;
    out.writeln("t = ", k, "/8 of a period: distance ", flat(later.position().si_value().norm(2.0, -1, false).div(km))[0], " km, speed ", flat(later.velocity().si_value().norm(2.0, -1, false).div(km))[0], " km/s");
  }
}
