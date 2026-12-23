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
  // check the mass-action law against the equilibrium solver: K_p = (x_X^2 / x_X2) (p / p0) at 3000 K, 1 atm
  const auto r = eq::tp(m, vec({3000.0}), vec({101325.0}), pluss::make_series(std::vector<double>{2.0}, {1, 1}).to(pluss::ScalarType::Float64));
  const double n2 = r.moles.select(-1, 0).reshape({-1}).select(0, 0).item<double>(), n1 = r.moles.select(-1, 1).reshape({-1}).select(0, 0).item<double>();
  const double ntot = n1 + n2;
  const double kp_solver = (n1 / ntot) * (n1 / ntot) / (n2 / ntot);
  const auto g = m.thermo().g_rt(vec({3000.0}));
  const double dg = 2.0 * g.select(-1, 1).reshape({-1}).select(0, 0).item<double>() - g.select(-1, 0).reshape({-1}).select(0, 0).item<double>();
  out.writeln("K_p from the solution   ", std::vector<double>{kp_solver});
  out.writeln("K_p from exp(-dG/RT)    ", std::vector<double>{std::exp(-dg)});
  // constant-volume problem: 1 mol of X2 in a 0.5 m^3 vessel at 3000 K
  const auto rv = eq::tv(m, vec({3000.0}), vec({0.5}), pluss::make_series(std::vector<double>{2.0}, {1, 1}).to(pluss::ScalarType::Float64));
  out.writeln("TV problem: moles X2, X ", rv.moles, ", pressure (atm) ", rv.pressure.div(101325.0));
}
