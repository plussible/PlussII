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
  const auto amount = ScalarQuantity<common::Amount>::from_si(1.0);
  const auto p = ScalarQuantity<common::Pressure>::from_si(101325.0);
  const auto at_25 = thermo::volume(amount, TemperaturePoint<>::from(25.0, common::units::celsius), p).si_value();
  const auto at_50 = thermo::volume(amount, TemperaturePoint<>::from(50.0, common::units::celsius), p).si_value();
  const auto at_596 = thermo::volume(amount, TemperaturePoint<>::from_si(596.3), p).si_value();
  out.writeln("V(50 C) / V(25 C) =", at_50 / at_25, ";  V(596.3 K) / V(298.15 K) =", at_596 / at_25);
}
