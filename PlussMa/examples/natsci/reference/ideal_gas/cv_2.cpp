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
  const auto rs = thermo::gas_const(ScalarQuantity<thermo::MolarMass>::from_si(0.0040026));
  const auto cv = thermo::cv(rs, ScalarQuantity<common::Dimensionless>::from_si(5.0 / 3.0));
  out.writeln("Rs =", rs.si_value(), " cv =", cv.si_value(), " cv / Rs =", cv.si_value() / rs.si_value());
}
