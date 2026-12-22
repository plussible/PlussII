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
  const auto p = pluss::make_series({100000.0, 200000.0, 500000.0});
  const auto v = thermo::volume(SeriesQuantity<common::Amount>::from_si(pluss::make_series({1.0, 1.0, 1.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0})), SeriesQuantity<common::Pressure>::from_si(p)).si_value();
  out.writeln("volume (m^3) =", v.items<double>());
  out.writeln("p V (J)      =", p.mul(v).items<double>(), " nRT =", 8.31446261815324 * 300.0);
}
