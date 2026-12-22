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
  const auto a = thermo::sound_speed(SeriesQuantity<common::Dimensionless>::from_si(pluss::make_series({1.4, 1.4, 1.4})), SeriesQuantity<thermo::SpecificGasConstant>::from_si(pluss::make_series({287.0, 287.0, 287.0})), TemperaturePoint<pluss::Series>::from_si(pluss::make_series({250.0, 500.0, 1000.0}))).si_value();
  out.writeln("a (m/s) =", a.items<double>(), " ratios to the first =", a.div(a.select(0, 0)).items<double>());
}
