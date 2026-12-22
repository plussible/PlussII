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
  const auto p = thermo::pressure(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from(0.0, common::units::celsius), ScalarQuantity<common::Volume>::from_si(0.0224));
  out.writeln("pressure =", p.si_value(), " Pa;  nRT/V =", 8.31446261815324 * 273.15 / 0.0224, " Pa");
}
