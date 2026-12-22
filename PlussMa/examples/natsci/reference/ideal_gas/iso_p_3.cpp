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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto p = thermo::iso_p(SeriesQuantity<common::Mass>::from_si(pluss::make_series({1.0, 1.0, 1.0})), SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({1004.6662, 1004.6662, 1004.6662})), SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({717.6187, 717.6187, 717.6187})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({250.0, 310.0, 500.0})));
  out.writeln("heat (J) =", p.heat.si_value().items<double>());
  out.writeln("work (J) =", p.work.si_value().items<double>());
}
