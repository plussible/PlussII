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
  out.print_defaults(PrintOptions{}.sci(2));
  const auto rs = ScalarQuantity<thermo::SpecificGasConstant>::from_si(287.0);
  const auto g = ScalarQuantity<common::Dimensionless>::from_si(1.4);
  out.writeln("error of the ratio =", thermo::heat_ratio(thermo::cp(rs, g), thermo::cv(rs, g)).si_value() - 1.4);
}
