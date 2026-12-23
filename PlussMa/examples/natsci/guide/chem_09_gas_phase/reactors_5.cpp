#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chem = pluss::ma::natsci::chemistry;
namespace kin = chem::kinetics;
namespace eq = chem::equilibrium;
namespace rx = chem::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

// A toy dissociation X2 -> 2 X with constant heat capacities. Thermodynamic data in the seven-coefficient polynomial form:
// cp/R = a1, h/RT = a1 + a6/T, s/R = a1 ln T + a7 (the other coefficients are zero).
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
// X2 -> 2 X, first order, k = 1e8 exp(-Ea / RT) with Ea = 100 kJ/mol (SI units: m, mol, s, J)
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
  const double r_gas = pluss::ma::natsci::common::constants::codata2022::molar_gas_constant.measurement.value().si_value();  // J/(mol K), read inside a function
  // three isothermal vessels at 1400, 1700 and 2000 K, each 1 atm of pure X2: one call, three lanes
  const auto t = vec({1400.0, 1700.0, 2000.0});
  const auto x2 = t.reciprocal().mul(101325.0 / r_gas);   // mol/m^3 of X2 at 1 atm
  const auto y0 = rx::make_state(t, x2.unsqueeze(-1).unite(std::vector<pluss::Series>{x2.mul(0.0).unsqueeze(-1)}, -1));
  const auto times = vec({0.0, 1e-5, 1e-4, 1e-3, 1e-2});
  const auto path = rx::trajectory(m, y0, times, false);
  out.writeln("shape [times, vessels, 1 + species] ", path.sizes()[0], " x ", path.sizes()[1], " x ", path.sizes()[2]);
  out.writeln("fraction of X2 left at 10, 100, 1000, 10000 microseconds, vessel at 1400 K ", path.slice(0, 1, 5, 1).select(-1, 1).select(-1, 0).div(x2.select(0, 0)));
  out.writeln("1700 K ", path.slice(0, 1, 5, 1).select(-1, 1).select(-1, 1).div(x2.select(0, 1)));
  out.writeln("2000 K ", path.slice(0, 1, 5, 1).select(-1, 1).select(-1, 2).div(x2.select(0, 2)));
}
