#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace kinetics = chemistry::kinetics;
using chemistry::thermo::SpeciesData;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// one species: name, atoms, molar mass (kg/mol), NASA-7 validity range, and the low- and high-temperature coefficient sets
static SpeciesData species(const char *name, std::vector<std::pair<std::string, double>> atoms, double mass, double t_min, double t_mid, double t_max,
                           std::array<double, 7> low, std::array<double, 7> high) {
  SpeciesData s;
  s.name = name; s.composition = std::move(atoms); s.molar_mass = mass; s.t_min = t_min; s.t_mid = t_mid; s.t_max = t_max; s.low = low; s.high = high;
  return s;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(4).with_sep(""));
  // oxygen molecules and atoms in an argon bath
  const std::vector<SpeciesData> gases = {
      species("O2", {{"O", 2}}, 31.998e-3, 200, 1000, 3500, {3.78245636, -2.99673416e-03, 9.84730201e-06, -9.68129509e-09, 3.24372837e-12, -1063.94356, 3.65767573},
              {3.28253784, 1.48308754e-03, -7.57966669e-07, 2.09470555e-10, -2.16717794e-14, -1088.45772, 5.45323129}),
      species("O", {{"O", 1}}, 15.999e-3, 200, 1000, 3500, {3.1682671, -3.27931884e-03, 6.64306396e-06, -6.12806624e-09, 2.11265971e-12, 2.91222592e+04, 2.05193346},
              {2.56942078, -8.59741137e-05, 4.19484589e-08, -1.00177799e-11, 1.22833691e-15, 2.92175791e+04, 4.78433864}),
      species("AR", {{"Ar", 1}}, 39.95e-3, 300, 1000, 5000, {2.5, 0, 0, 0, 0, -745.375, 4.366}, {2.5, 0, 0, 0, 0, -745.375, 4.366})};
  // O + O + M -> O2 + M with A = 1.2e17 cm^6 mol^-2 s^-1, T^-1 and no barrier; argon is a weaker third body than the others
  kinetics::ReactionSpec recombination;
  recombination.reactants = {{"O", 2}};
  recombination.products = {{"O2", 1}};
  recombination.type = kinetics::Type::ThreeBody;
  recombination.a = 1.2e17;
  recombination.b = -1.0;
  recombination.ea = 0.0;
  recombination.efficiencies = {{"AR", 0.83}};
  // the rate constants are written in the usual centimetre-mole-second-calorie units; the engine works in SI internally
  const kinetics::Mechanism mech(gases, {recombination}, vec({300.0}), kinetics::Units::cgs_cal());
  // the state: 3000 K and the concentrations of O2, O and Ar in mol/m^3
  const auto t = vec({3000.0});
  const auto c = vec({4.0, 8.0, 20.0}).reshape({1, 3});
  const auto q = mech.rates_of_progress(t, c);
  out.writeln("forward progress  (mol/m^3/s) ", flat(q.forward));
  out.writeln("reverse progress  (mol/m^3/s) ", flat(q.reverse));
  const auto omega = mech.net_production_rates(t, c);
  out.writeln("net production O2, O, Ar      ", flat(omega));
  // atoms are conserved: the production rate times the composition matrix gives the rate of change of each element
  out.writeln("element rates (O, Ar)         ", flat(omega.matmul(mech.composition())));
  // evaluating the thermodynamic polynomials once and passing them in gives the same rates: this is what a reactor does at every step
  const auto props = mech.thermo().eval(t);
  out.writeln("with shared thermo            ", flat(mech.net_production_rates(t, c, props)));
  // choose [O2] = K_c [O]^2 and the two directions cancel exactly
  const double kc = flat(mech.equilibrium_constants(t))[0];
  const auto balanced = vec({kc * 64.0, 8.0, 20.0}).reshape({1, 3});
  out.writeln("at equilibrium [O2] = Kc [O]^2 = ", kc * 64.0);
  out.writeln("net production at that state   ", flat(mech.net_production_rates(t, balanced)));
}
