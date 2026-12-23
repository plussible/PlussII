#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace astro = natsci::physics::astro;
namespace common = natsci::common;
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the same orbit entered twice: once in metres and metres per second, once with the numbers 7000 and 7.5 typed as if the units were kilometres
  const auto mu = common::ScalarQuantity<astro::GravParam>::from_si(3.986004418e14);
  const auto describe = [&](const char *label, double radius, double speed) {
    const auto state = astro::make_state(common::SeriesQuantity<common::Length>::from_si(pluss::series::make({radius, 0.0, 0.0})),
                                         common::SeriesQuantity<common::Speed>::from_si(pluss::series::make({0.0, speed, 0.0})));
    const auto elements = astro::to_elem(state, mu);
    out.writeln(label, ": semi-major axis (km) = ", flat(elements.axis().si_value().div(1000.0)), ", eccentricity = ", flat(elements.ecc().si_value()), ", period (min) = ", flat(astro::period(elements, mu).si_value().div(60.0)));
  };
  describe("in metres and m/s     ", 7000.0e3, 7.5e3);
  describe("km typed as metres    ", 7000.0, 7.5);
}
