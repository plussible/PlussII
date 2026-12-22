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
  const auto t = pluss::make_series({200.0, 300.0, 600.0, 1200.0});
  const auto b = thermo::beta(TemperaturePoint<pluss::Series>::from_si(t)).si_value();
  out.writeln("beta (1/K) =", b.items<double>(), " beta T =", b.mul(t).items<double>());
}
