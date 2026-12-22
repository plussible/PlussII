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
  const auto g = thermo::heat_ratio(ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187));
  out.writeln("gamma =", g.si_value());
}
