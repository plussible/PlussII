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
  // one mole of X2 (two moles of the element X), at 1 atm, over six temperatures
  const auto t = vec({1000.0, 1500.0, 2000.0, 2500.0, 3000.0, 4000.0});
  const auto p = t.mul(0.0).add(101325.0);
  const auto b0 = pluss::make_series(std::vector<double>{2, 2, 2, 2, 2, 2}, {6, 1}).to(pluss::ScalarType::Float64);
  const auto r = eq::tp(m, t, p, b0);
  out.writeln("converged ", r.converged ? "yes" : "no", ", iterations ", std::to_string(r.iterations));
  out.writeln("temperature (K)      ", flat(t));
  out.writeln("moles of X2          ", flat(r.moles.select(-1, 0)));
  out.writeln("moles of X           ", flat(r.moles.select(-1, 1)));
  out.writeln("element X conserved  ", flat(r.moles.select(-1, 0).mul(2.0).add(r.moles.select(-1, 1))));
  // pressure: the same cell at 1200 K and 0.01, 0.1, 1, 10 atm; dissociation is favoured at low pressure
  const auto t2 = vec({1200.0, 1200.0, 1200.0, 1200.0});
  const auto p2 = vec({1013.25, 10132.5, 101325.0, 1013250.0});
  const auto b2 = pluss::make_series(std::vector<double>{2, 2, 2, 2}, {4, 1}).to(pluss::ScalarType::Float64);
  const auto r2 = eq::tp(m, t2, p2, b2);
  out.writeln("pressure (atm)       ", std::vector<double>{0.01, 0.1, 1.0, 10.0});
  out.writeln("moles of X2          ", flat(r2.moles.select(-1, 0)));
  out.writeln("moles of X           ", flat(r2.moles.select(-1, 1)));
}
