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
  const auto v = thermo::volume(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from(0.0, common::units::celsius), ScalarQuantity<common::Pressure>::from_si(100000.0));
  out.writeln("molar volume =", v.in(common::units::cubic_metre) * 1000.0, " litres;  RT/p =", 8.31446261815324 * 273.15 / 100000.0 * 1000.0, " litres");
}
