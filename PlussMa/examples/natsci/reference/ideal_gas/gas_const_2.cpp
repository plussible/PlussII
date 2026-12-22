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
  const auto m = pluss::make_series({0.00201588, 0.0040026, 0.0280134, 0.0440095});
  const auto r = thermo::gas_const(SeriesQuantity<thermo::MolarMass>::from_si(m)).si_value();
  out.writeln("R_s (J/(kg K)) =", r.items<double>());
  out.writeln("R_s M (the molar constant) =", r.mul(m).items<double>());
}
