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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto m = pluss::make_series({0.00201588, 0.0280134});
  const auto r = thermo::gas_const(SeriesQuantity<thermo::MolarMass>::from_si(m));
  const auto rho = thermo::density(SeriesQuantity<common::Pressure>::from_si(pluss::make_series({101325.0, 101325.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({273.15, 273.15})), r);
  out.writeln("density (kg/m^3) =", rho.si_value().items<double>());
}
