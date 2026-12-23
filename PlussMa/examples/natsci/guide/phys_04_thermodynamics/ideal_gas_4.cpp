#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace thermo = pluss::ma::natsci::physics::thermo;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // room temperature, 25 degrees Celsius, entered two ways: as a temperature in Celsius, and as the bare number 25 taken to be kelvin
  const auto amount = common::ScalarQuantity<common::Amount>::from_si(1.0);
  const auto pressure = common::ScalarQuantity<common::Pressure>::from_si(101325.0);
  const auto celsius = common::TemperaturePoint<>::from(25.0, common::units::celsius);
  const auto kelvin_by_mistake = common::TemperaturePoint<>::from_si(25.0);
  out.writeln("25 degrees Celsius: temperature ", celsius.si_value(), " K, volume ", thermo::volume(amount, celsius, pressure).in(common::units::cubic_metre) * 1000.0, " litres");
  out.writeln("25 read as kelvin : temperature ", kelvin_by_mistake.si_value(), " K, volume ", thermo::volume(amount, kelvin_by_mistake, pressure).in(common::units::cubic_metre) * 1000.0, " litres");
}
