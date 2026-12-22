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
  const auto v1 = SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.01, 0.01, 0.01, 0.01}));
  const auto v2 = SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.02, 0.04, 0.08, 0.16}));
  const auto p = thermo::iso_t(SeriesQuantity<common::Amount>::from_si(pluss::make_series({1.0, 1.0, 1.0, 1.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0, 300.0})), v1, v2);
  out.writeln("work (J) =", p.work.si_value().items<double>(), " nRT ln 2 =", 8.31446261815324 * 300.0 * std::log(2.0));
}
