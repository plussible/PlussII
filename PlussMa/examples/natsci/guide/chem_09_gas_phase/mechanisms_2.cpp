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
  // net production of X2 and X on a grid of 4 temperatures and 3 compositions at once: shape [4, 3, 2]
  const auto t = vec({1000.0, 1500.0, 2000.0, 2500.0}).unsqueeze(-1).expand({4, 3}).contiguous();
  const auto x = vec({0.9, 0.5, 0.1});
  const auto c = x.unsqueeze(-1).unite(std::vector<pluss::Series>{x.neg().add(1.0).unsqueeze(-1)}, -1).unsqueeze(0).expand({4, 3, 2}).contiguous();
  const auto w = m.net_production_rates(t, c);
  out.writeln("shape of the result ", w.sizes()[0], " x ", w.sizes()[1], " x ", w.sizes()[2]);
  out.writeln("net production of X (mol/m^3/s), rows 1000..2500 K, columns x(X2) = 0.9, 0.5, 0.1");
  const auto wx = w.select(-1, 1);
  for (int i = 0; i < 4; ++i) out.writeln(wx.select(0, i));
  // the rate vanishes where the composition is at equilibrium: find the ratio c_X^2 / c_X2 that equals Kc at 1500 K
  out.writeln("Kc at 1500 K (mol/m^3) ", m.equilibrium_constants(vec({1500.0})));
}
