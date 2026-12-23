#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace thermo = pluss::ma::natsci::physics::thermo;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // 1 kg of air heated from 300 K to 400 K at constant pressure: iso_p takes cp first, then cv. Swapping them changes the work
  const auto mass = common::ScalarQuantity<common::Mass>::from_si(1.0);
  const auto cv = common::ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187);
  const auto cp = common::ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662);
  const auto cold = common::TemperaturePoint<>::from_si(300.0), hot = common::TemperaturePoint<>::from_si(400.0);
  const auto right = thermo::iso_p(mass, cp, cv, cold, hot);
  out.writeln("iso_p(mass, cp, cv, ...): heat ", right.heat.si_value(), " J, work out ", right.work.si_value(), " J");
  try {
    const auto swapped = thermo::iso_p(mass, cv, cp, cold, hot);
    out.writeln("iso_p(mass, cv, cp, ...): heat ", swapped.heat.si_value(), " J, work out ", swapped.work.si_value(), " J");
  } catch (const pluss::Error &e) {
    out.writeln("swapped: ", e.message());
  }
  // iso_s reports the work the gas does, so compressing gives a negative number; the work done on the gas is its negative
  const auto gamma = common::ScalarQuantity<common::Dimensionless>::from_si(1.4);
  const auto big = common::ScalarQuantity<common::Volume>::from_si(0.8), small = common::ScalarQuantity<common::Volume>::from_si(0.2);
  const auto squeeze = thermo::iso_s(mass, cv, gamma, cold, big, small);
  out.writeln("compression: work out = ", squeeze.work.si_value(), " J (negative: the surroundings did work on the gas)");
}
