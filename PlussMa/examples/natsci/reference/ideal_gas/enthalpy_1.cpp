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
  const auto h = thermo::enthalpy(ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), TemperaturePoint<>::from(15.0, common::units::celsius));
  out.writeln("h =", h.si_value() / 1000.0, " kJ/kg;  cp T =", 1004.6662 * 288.15 / 1000.0);
}
