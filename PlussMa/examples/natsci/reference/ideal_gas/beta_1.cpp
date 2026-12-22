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
  out.print_defaults(PrintOptions{}.fixed(6));
  out.writeln("beta =", thermo::beta(TemperaturePoint<>::from(0.0, common::units::celsius)).si_value(), " 1/K;  1/273.15 =", 1.0 / 273.15);
}
