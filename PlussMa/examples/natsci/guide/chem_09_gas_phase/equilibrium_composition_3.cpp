#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chem = pluss::ma::natsci::chemistry;
namespace kin = chem::kinetics;
namespace eq = chem::equilibrium;
namespace rx = chem::reactor;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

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
  // the enthalpy of one mole of X2 at 3000 K, found from the model, defines the starting point of a constant-pressure problem
  const auto b0 = pluss::make_series(std::vector<double>{2.0}, {1, 1}).to(pluss::ScalarType::Float64);
  const auto at3000 = eq::tp(m, vec({3000.0}), vec({101325.0}), b0);
  const auto h_rt = m.thermo().h_rt(vec({3000.0}));            // [1, 2] species enthalpy / RT
  const double rt = pluss::ma::natsci::common::constants::codata2022::molar_gas_constant.measurement.value().si_value() * 3000.0;
  const double h = (flat(at3000.moles.mul(h_rt))[0] + flat(at3000.moles.mul(h_rt))[1]) * rt;
  out.writeln("enthalpy of the equilibrium mixture at 3000 K (J) ", std::vector<double>{h});
  // given that enthalpy and the pressure, the solver finds the temperature back
  const auto hp = eq::hp(m, vec({101325.0}), vec({h}), b0);
  out.writeln("converged ", hp.converged ? "yes" : "no", ", iterations ", std::to_string(hp.iterations));
  out.writeln("temperature (K)  ", flat(hp.temperature));
  out.writeln("moles of X2, X   ", flat(hp.moles));
  // the same enthalpy at ten times the pressure gives a lower temperature
  const auto hp10 = eq::hp(m, vec({1013250.0}), vec({h}), b0);
  out.writeln("temperature at 10 atm (K) ", flat(hp10.temperature));
}
