#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto e = thermo::energy(ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), TemperaturePoint<>::from(15.0, common::units::celsius));
  out.writeln("e =", e.si_value() / 1000.0, " kJ/kg;  cv T =", 717.6187 * 288.15 / 1000.0);
}
