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
  const auto g = thermo::heat_ratio(SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({520.3, 1039.0, 846.0})), SeriesQuantity<thermo::SpecificHeat>::from_si(pluss::make_series({312.2, 742.0, 657.0})));
  out.writeln("gamma =", g.si_value().items<double>());
}
