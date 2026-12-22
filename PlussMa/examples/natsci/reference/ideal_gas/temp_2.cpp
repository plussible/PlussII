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
  const auto t0 = TemperaturePoint<>::from(80.0, common::units::celsius);
  const auto n = ScalarQuantity<common::Amount>::from_si(3.0);
  const auto v = ScalarQuantity<common::Volume>::from_si(0.1);
  const auto p = thermo::pressure(n, t0, v);
  out.writeln("pressure =", p.si_value(), " Pa, recovered T =", thermo::temp(p, v, n).si_value(), " K, started at", t0.si_value(), " K");
}
