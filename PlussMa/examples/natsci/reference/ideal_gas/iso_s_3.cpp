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
  const auto cv = SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({717.6187, 717.6187, 717.6187}));
  const auto p = thermo::iso_s(SeriesQuantity<common::Mass>::from_si(pluss::make_series({1.0, 1.0, 1.0})), cv, SeriesQuantity<common::Dimensionless>::from_si(pluss::make_series({1.667, 1.4, 1.2})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0})), SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.1, 0.1, 0.1})), SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.2, 0.2, 0.2})));
  out.writeln("final T (K) =", p.final_temp.si_value().items<double>());
}
