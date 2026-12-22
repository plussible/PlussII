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
  const auto n = thermo::moles(ScalarQuantity<common::Pressure>::from_si(200000.0), ScalarQuantity<common::Volume>::from_si(0.01), TemperaturePoint<>::from(20.0, common::units::celsius));
  out.writeln("n =", n.si_value(), " mol;  pV/(RT) =", 200000.0 * 0.01 / (8.31446261815324 * 293.15), " mol");
}
