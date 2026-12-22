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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto rho = thermo::density(ScalarQuantity<common::Pressure>::from_si(101325.0), TemperaturePoint<>::from(15.0, common::units::celsius), ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475));
  out.writeln("density =", rho.si_value(), " kg/m^3;  p/(Rs T) =", 101325.0 / (287.0475 * 288.15));
}
