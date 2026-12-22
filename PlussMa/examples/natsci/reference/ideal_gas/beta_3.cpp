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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto amount = ScalarQuantity<common::Amount>::from_si(1.0);
  const auto p = ScalarQuantity<common::Pressure>::from_si(101325.0);
  const double v1 = thermo::volume(amount, TemperaturePoint<>::from_si(299.0), p).si_value();
  const double v2 = thermo::volume(amount, TemperaturePoint<>::from_si(301.0), p).si_value();
  out.writeln("finite difference =", (v2 - v1) / (0.5 * (v1 + v2)) / 2.0, " 1/K;  beta(300 K) =", thermo::beta(TemperaturePoint<>::from_si(300.0)).si_value(), " 1/K");
}
