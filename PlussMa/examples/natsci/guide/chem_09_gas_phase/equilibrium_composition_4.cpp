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
  const auto b0 = pluss::make_series(std::vector<double>{2.0}, {1, 1}).to(pluss::ScalarType::Float64);
  // an element that the species do not contain makes no species possible; zero atoms of the only element also does
  try {
    eq::tp(m, vec({1000.0}), vec({101325.0}), pluss::make_series(std::vector<double>{0.0}, {1, 1}).to(pluss::ScalarType::Float64));
  } catch (const pluss::Error &e) {
    out.writeln("no atoms        : ", e.message());
  }
  // element totals with the wrong number of columns
  try {
    eq::tp(m, vec({1000.0}), vec({101325.0}), pluss::make_series(std::vector<double>{2.0, 1.0}, {1, 2}).to(pluss::ScalarType::Float64));
  } catch (const pluss::Error &e) {
    out.writeln("two elements    : ", e.message());
  }
  // limiting the iterations: the result is returned, flagged as not converged
  eq::Options few;
  few.max_iterations = 2;
  const auto r = eq::tp(m, vec({1000.0}), vec({101325.0}), b0, few);
  out.writeln("2 iterations : converged ", r.converged ? "yes" : "no", ", moles X2, X ", flat(r.moles));
  const auto ok = eq::tp(m, vec({1000.0}), vec({101325.0}), b0);
  out.writeln("default      : converged ", ok.converged ? "yes" : "no", ", moles X2, X ", flat(ok.moles));
}
