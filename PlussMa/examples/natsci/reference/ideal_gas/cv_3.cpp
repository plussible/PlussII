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
  const auto g = pluss::make_series({1.1, 1.2, 1.4, 1.67});
  const auto cv = thermo::cv(SeriesQuantity<thermo::SpecificGasConstant>::from_si(pluss::make_series({287.0, 287.0, 287.0, 287.0})), SeriesQuantity<common::Dimensionless>::from_si(g)).si_value();
  out.writeln("cv (J/(kg K)) =", cv.items<double>(), " cv (gamma - 1) / Rs =", cv.mul(g.sub(1.0)).div(287.0).items<double>());
}
