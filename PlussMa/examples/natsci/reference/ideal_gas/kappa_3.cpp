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
  out.print_defaults(PrintOptions{}.sci(4));
  const auto amount = ScalarQuantity<common::Amount>::from_si(1.0);
  const auto t = TemperaturePoint<>::from_si(300.0);
  const double v1 = thermo::volume(amount, t, ScalarQuantity<common::Pressure>::from_si(100000.0)).si_value();
  const double v2 = thermo::volume(amount, t, ScalarQuantity<common::Pressure>::from_si(100100.0)).si_value();
  out.writeln("finite difference =", -(v2 - v1) / (0.5 * (v1 + v2)) / 100.0, " 1/Pa;  kappa(100.05 kPa) =", thermo::kappa(ScalarQuantity<common::Pressure>::from_si(100050.0)).si_value(), " 1/Pa");
}
