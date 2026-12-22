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
  const auto rs = ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0475);
  const auto t = TemperaturePoint<>::from_si(350.0);
  const auto p = thermo::pressure(ScalarQuantity<thermo::MassDensity>::from_si(0.9), t, rs);
  out.writeln("pressure =", p.si_value(), " Pa, density back =", thermo::density(p, t, rs).si_value(), " kg/m^3, started at 0.9");
}
