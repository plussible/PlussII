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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto t = TemperaturePoint<>::from_si(400.0);
  const auto h = thermo::enthalpy(ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), t).si_value();
  const auto e = thermo::energy(ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), t).si_value();
  out.writeln("h - e =", h - e, " J/kg;  Rs T =", 287.0475 * 400.0, " J/kg");
}
