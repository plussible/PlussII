#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chem = pluss::ma::natsci::chemistry;
namespace kin = chem::kinetics;
namespace rx = chem::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

// A toy dissociation X2 -> 2 X with constant heat capacities (SI units: m, mol, s, J).
static std::vector<chem::thermo::SpeciesData> species() {
  chem::thermo::SpeciesData x2, x;
  x2.name = "X2"; x2.composition = {{"X", 2}}; x2.molar_mass = 0.040;
  x2.t_min = 200; x2.t_mid = 1000; x2.t_max = 5000;
  x2.low = x2.high = {3.5, 0, 0, 0, 0, 0.0, 0.0};
  x.name = "X"; x.composition = {{"X", 1}}; x.molar_mass = 0.020;
  x.t_min = 200; x.t_mid = 1000; x.t_max = 5000;
  x.low = x.high = {2.5, 0, 0, 0, 0, 6000.0, 2.0};
  return {x2, x};
}
static std::vector<kin::ReactionSpec> reactions() {
  kin::ReactionSpec r;
  r.reactants = {{"X2", 1}};
  r.products = {{"X", 2}};
  r.a = 1e8; r.b = 0.0; r.ea = 100000.0;
  return {r};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const kin::Mechanism m(species(), reactions(), vec({300.0}));
  // pure X2 at 1 atm in a vessel at each of the given temperatures
  const auto start = [&](const pluss::Series &temperature) {
    const auto c = temperature.reciprocal().mul(101325.0 / 8.31446261815324);
    return rx::make_state(temperature, c.unsqueeze(-1).unite(std::vector<pluss::Series>{c.mul(0.0).unsqueeze(-1)}, -1));
  };
  // adiabatic (the default): the dissociation takes heat, so the vessel cools as it goes; three vessels run as lanes
  const auto y0 = start(vec({1800.0, 2200.0, 2600.0}));
  const auto times = vec({0.0, 1e-5, 1e-4, 1e-3});
  const auto adiabatic = rx::trajectory(m, y0, times);
  const auto isothermal = rx::trajectory(m, y0, times, false);
  out.writeln("temperature of each vessel, adiabatic  ", adiabatic.select(-1, 0).select(0, 3));
  out.writeln("temperature of each vessel, isothermal ", isothermal.select(-1, 0).select(0, 3));
}
