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
  out.print_defaults(PrintOptions{}.sci(4));
  const auto p = pluss::make_series({101325.0, 1013250.0, 10132500.0});
  const auto k = thermo::kappa(SeriesQuantity<common::Pressure>::from_si(p)).si_value();
  out.writeln("kappa (1/Pa) =", k.items<double>(), " kappa p =", k.mul(p).items<double>());
}
