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
  const auto rs = SeriesQuantity<thermo::SpecificGasConstant>::from_si(pluss::make_series({287.0, 2077.0, 188.9}));
  const auto g = SeriesQuantity<common::Dimensionless>::from_si(pluss::make_series({1.4, 1.667, 1.289}));
  const auto diff = thermo::cp(rs, g).si_value().sub(thermo::cv(rs, g).si_value());
  out.writeln("cp - cv =", diff.items<double>(), " Rs = 287.0, 2077.0, 188.9");
}
