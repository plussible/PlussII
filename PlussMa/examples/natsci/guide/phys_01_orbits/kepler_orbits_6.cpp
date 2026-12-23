#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace astro = natsci::physics::astro;
namespace common = natsci::common;
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a period exists only for a bound orbit. At 7000 km, escape speed is sqrt(2) times the circular speed, about 1.414
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);
  const double r0 = 7000.0e3, circular = std::sqrt(3.986004418e14 / r0);
  for (double factor : {1.2, 1.4, 1.5}) {
    const auto state = astro::make_state(common::SeriesQuantity<common::Length>::from_si(pluss::series::make({r0, 0.0, 0.0})),
                                         common::SeriesQuantity<common::Speed>::from_si(pluss::series::make({0.0, factor * circular, 0.0})));
    const auto elements = astro::to_elem(state, mu);
    out.writeln("speed ", factor, " x circular: energy (MJ/kg) = ", flat(astro::energy(state, mu).si_value().div(1e6)), ", eccentricity = ", flat(elements.ecc().si_value()));
    try {
      out.writeln("    period (min) = ", flat(astro::period(elements, mu).si_value().div(60.0)));
    } catch (const pluss::Error &e) {
      out.writeln("    ", e.message());
    }
  }
}
