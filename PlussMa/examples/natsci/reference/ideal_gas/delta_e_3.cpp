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
  const auto du = thermo::delta_e(SeriesQuantity<common::Energy>::from_si(pluss::make_series({100.0, 250.0, 0.0})), SeriesQuantity<common::Energy>::from_si(pluss::make_series({100.0, 50.0, 75.0})));
  out.writeln("change in stored energy (J) =", du.si_value().items<double>());
}
