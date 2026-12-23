#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace astro = natsci::physics::astro;
namespace common = natsci::common;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const double km = 1000.0, deg = std::numbers::pi / 180.0;
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);
  // an orbit with a 26000 km axis and eccentricity 0.7, starting at perigee (true anomaly 0)
  const auto start = astro::make_elem(common::SeriesQuantity<common::Length>::from_si(vec({26000.0 * km})),
                                      common::SeriesQuantity<common::Dimensionless>::from_si(vec({0.7})),
                                      common::SeriesQuantity<common::Dimensionless>::from_si(vec({28.0 * deg})),
                                      common::SeriesQuantity<common::Dimensionless>::from_si(vec({0.0})),
                                      common::SeriesQuantity<common::Dimensionless>::from_si(vec({0.0})),
                                      common::SeriesQuantity<common::Dimensionless>::from_si(vec({0.0})));
  const double period = flat(astro::period(start, mu).si_value())[0];
  const double rate = flat(astro::mean_rate(start, mu).si_value())[0];
  out.writeln("period (h) = ", period / 3600.0, ", mean rate x period / (2 pi) = ", rate * period / (2.0 * std::numbers::pi));
  // advance the elements: the true anomaly changes quickly near perigee and slowly near apogee
  for (double fraction : {0.05, 0.1, 0.25, 0.5, 0.75, 0.95}) {
    const auto later = astro::advance(start, common::ScalarQuantity<common::Time>::from_si(period * fraction), mu);
    out.writeln(fraction, " of a period: true anomaly (deg) = ", flat(later.elements.phase().si_value().div(deg)), ", eccentric anomaly (deg) = ", flat(later.solve.anomaly.div(deg)));
  }
}
