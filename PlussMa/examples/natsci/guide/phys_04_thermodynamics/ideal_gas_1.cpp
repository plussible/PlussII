#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace thermo = pluss::ma::natsci::physics::thermo;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // one mole of an ideal gas at 0 degrees Celsius and 100 kPa
  const auto amount = common::ScalarQuantity<common::Amount>::from_si(1.0);
  const auto temperature = common::TemperaturePoint<>::from(0.0, common::units::celsius);
  const auto pressure = common::ScalarQuantity<common::Pressure>::from_si(100000.0);

  const auto volume = thermo::volume(amount, temperature, pressure);
  out.writeln("volume of one mole             = ", volume.in(common::units::cubic_metre) * 1000.0, " litres");
  // the other three relations recover each quantity from the other two
  out.writeln("pressure from n, T, V (kPa)    = ", thermo::pressure(amount, temperature, volume).si_value() / 1000.0);
  out.writeln("temperature from p, V, n (K)   = ", thermo::temp(pressure, volume, amount).si_value());
  out.writeln("amount from p, V, T (mol)      = ", thermo::moles(pressure, volume, temperature).si_value());
}
