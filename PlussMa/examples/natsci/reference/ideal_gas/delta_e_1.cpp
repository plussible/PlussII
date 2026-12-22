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
  out.print_defaults(PrintOptions{}.fixed(1));
  out.writeln("change in stored energy =", thermo::delta_e(ScalarQuantity<common::Energy>::from_si(500.0), ScalarQuantity<common::Energy>::from_si(200.0)).si_value(), " J");
}
