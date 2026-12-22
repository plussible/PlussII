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
  const auto n = thermo::moles(ScalarQuantity<common::Pressure>::from_si(101325.0), ScalarQuantity<common::Volume>::from_si(1.0), TemperaturePoint<>::from(15.0, common::units::celsius));
  out.writeln("n =", n.si_value(), " mol; mass of a cubic metre of air =", n.si_value() * 0.02896546, " kg (density 1.2250 kg/m^3)");
}
