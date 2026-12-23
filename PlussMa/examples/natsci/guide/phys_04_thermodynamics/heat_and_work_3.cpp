#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace thermo = pluss::ma::natsci::physics::thermo;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // compress 1 kg of air (0.8 m^3) adiabatically from 300 K, by compression ratios 2, 4, 8 and 16
  const auto mass = common::ScalarQuantity<common::Mass>::from_si(1.0);
  const auto cv = common::ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187);
  const auto gamma = common::ScalarQuantity<common::Dimensionless>::from_si(1.4);
  const auto start = common::TemperaturePoint<>::from_si(300.0);
  const auto big = common::ScalarQuantity<common::Volume>::from_si(0.8);
  for (double ratio : {2.0, 4.0, 8.0, 16.0}) {
    const auto small = common::ScalarQuantity<common::Volume>::from_si(0.8 / ratio);
    const auto path = thermo::iso_s(mass, cv, gamma, start, big, small);
    out.writeln("compression ratio ", ratio, ": final T = ", path.final_temp.si_value(), " K, work done on the gas = ", -path.work.si_value() / 1000.0, " kJ");
  }
}
