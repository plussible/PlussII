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
  const auto p = thermo::iso_p(ScalarQuantity<common::Mass>::from_si(3.0), ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), TemperaturePoint<>::from_si(300.0), TemperaturePoint<>::from_si(450.0));
  out.writeln("work =", p.work.si_value(), " J;  m Rs dT =", 3.0 * 287.0475 * 150.0, " J");
}
