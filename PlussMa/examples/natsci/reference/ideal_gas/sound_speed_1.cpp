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
  const auto a = thermo::sound_speed(ScalarQuantity<common::Dimensionless>::from_si(1.4), ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475), TemperaturePoint<>::from(15.0, common::units::celsius));
  out.writeln("a =", a.si_value(), " m/s;  sqrt(gamma Rs T) =", std::sqrt(1.4 * 287.0475 * 288.15));
}
