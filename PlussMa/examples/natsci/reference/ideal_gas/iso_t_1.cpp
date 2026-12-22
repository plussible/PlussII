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
  const auto p = thermo::iso_t(ScalarQuantity<common::Amount>::from_si(1.0), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.01), ScalarQuantity<common::Volume>::from_si(0.04));
  out.writeln("work =", p.work.si_value(), " J, heat =", p.heat.si_value(), " J, change in U =", p.delta_u.si_value(), " J;  nRT ln 4 =", 8.31446261815324 * 300.0 * std::log(4.0), " J");
}
