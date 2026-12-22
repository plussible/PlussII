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
  const auto w = thermo::work_out(SeriesQuantity<common::Energy>::from_si(pluss::make_series({1000.0, 1000.0, 1000.0})), SeriesQuantity<common::Energy>::from_si(pluss::make_series({700.0, 800.0, 1000.0})));
  out.writeln("work (J) =", w.si_value().items<double>());
}
