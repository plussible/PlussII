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
  const double r_gas = 8.31446261815324;
  const double c0 = 101325.0 / (r_gas * 2500.0);
  const auto y0 = rx::make_state(vec({2500.0}), pluss::make_series(std::vector<double>{c0, 0.0}, {1, 2}).to(pluss::ScalarType::Float64));
  // a step budget that is too small stops the integration before the end time: converged is false
  chem::reactor::stiff::Options tight;
  tight.max_steps = 5;
  const auto short_run = rx::integrate(m, y0, 1e-2, true, tight);
  out.writeln("5 steps allowed: converged ", short_run.converged ? "yes" : "no", ", reached time (microseconds) ", std::vector<double>{short_run.t * 1e6});
  const auto full = rx::integrate(m, y0, 1e-2, true);
  out.writeln("default budget : converged ", full.converged ? "yes" : "no", ", reached time (microseconds) ", std::vector<double>{full.t * 1e6});
  // a sampling grid that is too coarse puts the steepest-change time at the middle of an interval
  const std::vector<double> coarse{0.0, 1e-3, 1e-2};
  const std::vector<double> fine{0.0, 2e-7, 5e-7, 1e-6, 2e-6, 5e-6, 1e-5, 1e-4};
  out.writeln("steepest cooling, coarse grid (microseconds) ", flat(rx::max_slope_time(coarse, rx::trajectory(m, y0, coarse, true).select(-1, 0).neg()).mul(1e6)));
  out.writeln("steepest cooling, fine grid (microseconds)   ", flat(rx::max_slope_time(fine, rx::trajectory(m, y0, fine, true).select(-1, 0).neg()).mul(1e6)));
}
