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
  const auto rho = thermo::density(SeriesQuantity<common::Pressure>::from_si(pluss::make_series({101325.0, 54048.3, 26436.3})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({288.15, 255.65, 223.15})), SeriesQuantity<thermo::SpecificGasConstant>::from_si(pluss::make_series({287.0475, 287.0475, 287.0475})));
  out.writeln("density (kg/m^3) =", rho.si_value().items<double>(), "; tabulated values 1.2250, 0.7364, 0.4127 (the table rounds the gas constant)");
}
