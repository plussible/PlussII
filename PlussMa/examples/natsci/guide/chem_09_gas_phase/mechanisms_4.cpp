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
  const auto build = [&](double a, double efficiency_ar, const kinetics::Units &units) {
    kinetics::ReactionSpec r;
    r.reactants = {{"O", 2}};
    r.products = {{"O2", 1}};
    r.type = kinetics::Type::ThreeBody;
    r.a = a;
    r.b = -1.0;
    r.efficiencies = {{"AR", efficiency_ar}};
    return kinetics::Mechanism(gases, {r}, vec({300.0}), units);
  };
  const auto t = vec({2000.0});
  const auto c = vec({1.0, 2.0, 30.0}).reshape({1, 3});
  // the third-body concentration [M] = sum_k eff_k [k]: argon at 0.83 counts as 24.9 of its 30 mol/m^3
  const auto mech = build(1.2e17, 0.83, kinetics::Units::cgs_cal());
  out.writeln("[M]               ", flat(mech.third_body(c)));
  // the same rate constant written in SI units (1.2e17 cm^6 mol^-2 s^-1 = 1.2e5 m^6 mol^-2 s^-1) gives the same result
  const auto si = build(1.2e5, 0.83, kinetics::Units::si());
  out.writeln("k_f  cgs units   ", flat(mech.forward_rate_constants(t, c)));
  out.writeln("k_f  SI units    ", flat(si.forward_rate_constants(t, c)));
  // a weaker third body slows the reaction in proportion
  const auto inert = build(1.2e17, 0.0, kinetics::Units::cgs_cal());
  out.writeln("k_f  argon inert ", flat(inert.forward_rate_constants(t, c)));
}
