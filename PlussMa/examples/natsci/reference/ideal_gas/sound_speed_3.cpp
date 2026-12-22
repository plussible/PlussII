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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto rs = thermo::gas_const(SeriesQuantity<thermo::MolarMass>::from_si(pluss::make_series({0.02896546, 0.0040026, 0.0440095})));
  const auto a = thermo::sound_speed(SeriesQuantity<common::Dimensionless>::from_si(pluss::make_series({1.4, 1.667, 1.289})), rs, TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0, 300.0, 300.0})));
  out.writeln("a (m/s) =", a.si_value().items<double>());
}
