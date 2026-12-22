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
  const auto rho = ScalarQuantity<thermo::MassDensity>::from_si(1.225);
  const auto rs = ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475);
  const auto p = thermo::pressure(rho, TemperaturePoint<>::from(15.0, common::units::celsius), rs);
  out.writeln("pressure =", p.si_value(), " Pa;  rho Rs T =", 1.225 * 287.0475 * 288.15, " Pa");
}
