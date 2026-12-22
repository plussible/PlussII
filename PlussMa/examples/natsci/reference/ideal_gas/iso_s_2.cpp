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
  const auto p = thermo::iso_s(ScalarQuantity<common::Mass>::from_si(1.0), ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187), ScalarQuantity<common::Dimensionless>::from_si(1.4), TemperaturePoint<>::from_si(300.0), ScalarQuantity<common::Volume>::from_si(0.8), ScalarQuantity<common::Volume>::from_si(0.2));
  out.writeln("final T =", p.final_temp.si_value(), " K, work =", p.work.si_value(), " J;  T V^0.4 before =", 300.0 * std::pow(0.8, 0.4), ", after =", p.final_temp.si_value() * std::pow(0.2, 0.4));
}
