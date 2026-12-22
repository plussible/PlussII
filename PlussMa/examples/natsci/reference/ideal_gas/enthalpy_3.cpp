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
  const auto h = thermo::enthalpy(SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({1004.6662, 1004.6662, 1004.6662})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({400.0, 500.0, 600.0}))).si_value();
  const auto h0 = thermo::enthalpy(ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), TemperaturePoint<>::from_si(300.0)).si_value();
  out.writeln("heat (kJ/kg) =", h.sub(h0).div(1000.0).items<double>(), "; cp dT (kJ/kg) =", pluss::make_series({400.0, 500.0, 600.0}).sub(300.0).mul(1004.6662 / 1000.0).items<double>());
}
