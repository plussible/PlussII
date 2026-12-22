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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto q = thermo::heat_in(SeriesQuantity<common::Energy>::from_si(pluss::make_series({-10.0, 0.0, 40.0})), SeriesQuantity<common::Energy>::from_si(pluss::make_series({30.0, 30.0, 30.0})));
  out.writeln("heat (J) =", q.si_value().items<double>());
}
