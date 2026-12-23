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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const double km = 1000.0;
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);
  // the orbits of three satellites in one batch: the same position, three different speeds (circular, elliptic, escape)
  const auto r = pluss::series::make({7000.0 * km, 0.0, 0.0, 7000.0 * km, 0.0, 0.0, 7000.0 * km, 0.0, 0.0}).reshape({3, 3});
  const double circular = std::sqrt(3.986004418e14 / (7000.0 * km));
  const auto v = pluss::series::make({0.0, circular, 0.0, 0.0, 1.2 * circular, 0.0, 0.0, 1.5 * circular, 0.0}).reshape({3, 3});
  const auto state = astro::make_state(common::SeriesQuantity<common::Length>::from_si(r), common::SeriesQuantity<common::Speed>::from_si(v));
  out.writeln("speed / circular speed          = 1.0000, 1.2000, 1.5000");
  out.writeln("specific energy (MJ/kg)         = ", flat(astro::energy(state, mu).si_value().div(1e6)));
  const auto e = astro::to_elem(state, mu);
  out.writeln("eccentricity                    = ", flat(e.ecc().si_value()));
  out.writeln("bound orbit? (energy below zero) = ", flat(astro::energy(state, mu).si_value().lt(0.0).to(pluss::ScalarType::Float64)));
}
