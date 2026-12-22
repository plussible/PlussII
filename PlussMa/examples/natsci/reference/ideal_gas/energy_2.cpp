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
  const auto e = thermo::energy(SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({717.6187, 717.6187, 717.6187})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 400.0, 500.0}))).si_value();
  out.writeln("e (kJ/kg) =", e.div(1000.0).items<double>());
  out.writeln("e / cv (K) =", e.div(717.6187).items<double>());
}
