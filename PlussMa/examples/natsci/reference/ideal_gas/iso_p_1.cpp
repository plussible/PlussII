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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto p = thermo::iso_p(ScalarQuantity<common::Mass>::from_si(1.0), ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), TemperaturePoint<>::from_si(300.0), TemperaturePoint<>::from_si(400.0));
  out.writeln("heat =", p.heat.si_value(), " J, work =", p.work.si_value(), " J, change in U =", p.delta_u.si_value(), " J");
}
