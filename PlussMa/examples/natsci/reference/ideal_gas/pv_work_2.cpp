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
  const auto w = thermo::pv_work([](const SeriesQuantity<common::Volume> &v) { return SeriesQuantity<common::Pressure>::from_si(v.si_value().mul(0.0).add(2.0e5)); }, ScalarQuantity<common::Volume>::from_si(0.01), ScalarQuantity<common::Volume>::from_si(0.025));
  out.writeln("work =", w.value.si_value().item<double>(), " J;  p dV =", 2.0e5 * 0.015, " J");
}
