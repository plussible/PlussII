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
  out.writeln("R_s(air) =", thermo::gas_const(ScalarQuantity<thermo::MolarMass>::from_si(0.02896546)).si_value(), " J/(kg K);  R/M =", 8.31446261815324 / 0.02896546);
}
