#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace thermo = natsci::physics::thermo;

template <class Path> static void show(OutputEngine &out, const char *name, const Path &p) {
  out.writeln(name, ": final T = ", p.final_temp.si_value(), " K, heat in = ", p.heat.si_value(), " J, work out = ", p.work.si_value(), " J, change in U = ", p.delta_u.si_value(), " J");
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2).with_sep(""));
  // 1 kg of air: cv = 717.6 J/(kg K), cp = 1004.7 J/(kg K), heated from 300 K to 400 K
  const auto mass = common::ScalarQuantity<common::Mass>::from_si(1.0);
  const auto cv = common::ScalarQuantity<thermo::SpecificHeat>::from_si(717.6187);
  const auto cp = common::ScalarQuantity<thermo::SpecificHeat>::from_si(1004.6662);
  const auto cold = common::TemperaturePoint<>::from_si(300.0), hot = common::TemperaturePoint<>::from_si(400.0);

  show(out, "constant volume  ", thermo::iso_v(mass, cv, cold, hot));    // no work, all the heat is stored
  show(out, "constant pressure", thermo::iso_p(mass, cp, cv, cold, hot)); // the gas also pushes on its surroundings

  // the first law ties the three together: change in stored energy = heat in - work out
  const auto path = thermo::iso_p(mass, cp, cv, cold, hot);
  out.writeln("delta_e(heat, work) = ", thermo::delta_e(path.heat, path.work).si_value(), " J");
  out.writeln("heat_in(stored, work) = ", thermo::heat_in(path.delta_u, path.work).si_value(), " J");
  out.writeln("work_out(heat, stored) = ", thermo::work_out(path.heat, path.delta_u).si_value(), " J");
}
