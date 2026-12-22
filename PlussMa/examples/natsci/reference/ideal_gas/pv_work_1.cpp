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
  const auto n = SeriesQuantity<common::Amount>::from_si(pluss::series::make(1.0));
  const auto t = TemperaturePoint<>::from_si(300.0);
  const auto w = thermo::pv_work([&](const SeriesQuantity<common::Volume> &v) { return thermo::pressure(n, t, v); }, ScalarQuantity<common::Volume>::from_si(0.01), ScalarQuantity<common::Volume>::from_si(0.04));
  out.writeln("work =", w.value.si_value().item<double>(), " J, closed form", 8.31446261815324 * 300.0 * std::log(4.0), " J, converged =", w.converged ? "yes" : "no");
}
