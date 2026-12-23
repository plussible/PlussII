#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace thermo = natsci::physics::thermo;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // air: molar mass 28.96546 g/mol, heat ratio 1.4, at sea-level pressure and 15 degrees Celsius
  const auto molar_mass = natsci::common::ScalarQuantity<thermo::MolarMass>::from_si(0.02896546);
  const auto gamma = natsci::common::ScalarQuantity<natsci::common::Dimensionless>::from_si(1.4);
  const auto pressure = natsci::common::ScalarQuantity<natsci::common::Pressure>::from_si(101325.0);
  const auto temperature = natsci::common::TemperaturePoint<>::from(15.0, natsci::common::units::celsius);

  const auto r = thermo::gas_const(molar_mass);
  const auto cv = thermo::cv(r, gamma), cp = thermo::cp(r, gamma);
  out.writeln("specific gas constant R  = ", r.si_value(), " J/(kg K)");
  out.writeln("cv                       = ", cv.si_value(), " J/(kg K)");
  out.writeln("cp                       = ", cp.si_value(), " J/(kg K)");
  out.writeln("cp / cv                  = ", thermo::heat_ratio(cp, cv).si_value());
  out.writeln("density                  = ", thermo::density(pressure, temperature, r).si_value(), " kg/m^3");
  out.writeln("speed of sound           = ", thermo::sound_speed(gamma, r, temperature).si_value(), " m/s");
  out.writeln("internal energy (cv T)   = ", thermo::energy(cv, temperature).si_value() / 1000.0, " kJ/kg");
  out.writeln("enthalpy (cp T)          = ", thermo::enthalpy(cp, temperature).si_value() / 1000.0, " kJ/kg");
  out.writeln("isothermal compressibility 1/p = ", thermo::kappa(pressure).si_value() * 1.0e6, " 1/MPa");
  out.writeln("expansion coefficient 1/T      = ", thermo::beta(temperature).si_value(), " 1/K");
}
