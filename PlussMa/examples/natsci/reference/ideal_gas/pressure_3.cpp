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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto t = pluss::make_series({300.0, 450.0, 600.0});
  const auto p = thermo::pressure(SeriesQuantity<common::Amount>::from_si(pluss::make_series({2.0, 2.0, 2.0})), TemperaturePoint<pluss::Series>::from_si(t), SeriesQuantity<common::Volume>::from_si(pluss::make_series({0.05, 0.05, 0.05}))).si_value();
  out.writeln("pressure (Pa) =", p.items<double>());
  out.writeln("ratio to the first lane =", p.div(p.select(0, 0)).items<double>(), " temperature ratios =", t.div(300.0).items<double>());
}
