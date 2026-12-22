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
  const auto t = thermo::temp(ScalarQuantity<common::Pressure>::from_si(101325.0), ScalarQuantity<common::Volume>::from_si(0.022414), ScalarQuantity<common::Amount>::from_si(1.0));
  out.writeln("T =", t.si_value(), " K;  pV/(nR) =", 101325.0 * 0.022414 / 8.31446261815324, " K");
}
