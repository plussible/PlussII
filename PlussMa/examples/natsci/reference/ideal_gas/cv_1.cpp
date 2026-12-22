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
  const auto cv = thermo::cv(ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475), ScalarQuantity<common::Dimensionless>::from_si(1.4));
  out.writeln("cv =", cv.si_value(), " J/(kg K);  Rs / 0.4 =", 287.0475 / 0.4);
}
