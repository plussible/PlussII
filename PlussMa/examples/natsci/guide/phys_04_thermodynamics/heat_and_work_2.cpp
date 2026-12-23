#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace thermo = natsci::physics::thermo;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // one mole of air at 300 K expands from 10 litres to 40 litres, in two ways
  const auto amount = common::ScalarQuantity<common::Amount>::from_si(1.0);
  const auto start = common::TemperaturePoint<>::from_si(300.0);
  const auto v1 = common::ScalarQuantity<common::Volume>::from_si(0.010), v2 = common::ScalarQuantity<common::Volume>::from_si(0.040);

  // 1. isothermal: the gas stays at 300 K, so the work it does is paid for by heat flowing in
  const auto isothermal = thermo::iso_t(amount, start, v1, v2);
  out.writeln("isothermal: final T = ", isothermal.final_temp.si_value(), " K, work out = ", isothermal.work.si_value(), " J, heat in = ", isothermal.heat.si_value(), " J, change in U = ", isothermal.delta_u.si_value(), " J");

  // 2. adiabatic: no heat flows, so the gas cools as it does the work (0.029 kg of air, gamma = 1.4)
  const auto mass = common::ScalarQuantity<common::Mass>::from_si(0.02896546);
  const auto cv = common::ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187);
  const auto gamma = common::ScalarQuantity<common::Dimensionless>::from_si(1.4);
  const auto adiabatic = thermo::iso_s(mass, cv, gamma, start, v1, v2);
  out.writeln("adiabatic:  final T = ", adiabatic.final_temp.si_value(), " K, work out = ", adiabatic.work.si_value(), " J, heat in = ", adiabatic.heat.si_value(), " J, change in U = ", adiabatic.delta_u.si_value(), " J");

  // 3. the work is the area under the pressure curve: integrate p(V) = n R T / V from V1 to V2
  const auto moles = common::SeriesQuantity<common::Amount>::from_si(pluss::series::make(1.0));
  const auto area = thermo::pv_work(
      [moles, start](const common::SeriesQuantity<common::Volume> &volume) { return thermo::pressure(moles, start, volume); }, v1, v2);
  out.writeln("area under p(V) by quadrature = ", area.value.si_value().item<double>(), " J, converged = ", area.converged ? "yes" : "no");
  out.writeln("closed form n R T ln(V2/V1)   = ", 8.31446261815324 * 300.0 * std::log(4.0), " J");
}
