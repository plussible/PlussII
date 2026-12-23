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


// oxygen molecules and atoms in an argon bath
static std::vector<SpeciesData> gases() {
  return {
      species("O2", {{"O", 2}}, 31.998e-3, 200, 1000, 3500, {3.78245636, -2.99673416e-03, 9.84730201e-06, -9.68129509e-09, 3.24372837e-12, -1063.94356, 3.65767573},
              {3.28253784, 1.48308754e-03, -7.57966669e-07, 2.09470555e-10, -2.16717794e-14, -1088.45772, 5.45323129}),
      species("O", {{"O", 1}}, 15.999e-3, 200, 1000, 3500, {3.1682671, -3.27931884e-03, 6.64306396e-06, -6.12806624e-09, 2.11265971e-12, 2.91222592e+04, 2.05193346},
              {2.56942078, -8.59741137e-05, 4.19484589e-08, -1.00177799e-11, 1.22833691e-15, 2.92175791e+04, 4.78433864}),
      species("AR", {{"Ar", 1}}, 39.95e-3, 300, 1000, 5000, {2.5, 0, 0, 0, 0, -745.375, 4.366}, {2.5, 0, 0, 0, 0, -745.375, 4.366})};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(4).with_sep(""));
  // the same recombination, once reversible (the default) and once marked irreversible
  const auto build = [&](bool reversible) {
    kinetics::ReactionSpec r;
    r.reactants = {{"O", 2}};
    r.products = {{"O2", 1}};
    r.type = kinetics::Type::ThreeBody;
    r.a = 1.2e17;
    r.b = -1.0;
    r.reversible = reversible;
    return kinetics::Mechanism(gases(), {r}, vec({300.0}), kinetics::Units::cgs_cal());
  };
  const auto both = build(true), forward_only = build(false);
  const auto t = vec({3000.0});
  const auto c = vec({4.0, 8.0, 20.0}).reshape({1, 3});
  out.writeln("reversible:   forward ", flat(both.rates_of_progress(t, c).forward), "  reverse ", flat(both.rates_of_progress(t, c).reverse));
  out.writeln("irreversible: forward ", flat(forward_only.rates_of_progress(t, c).forward), "  reverse ", flat(forward_only.rates_of_progress(t, c).reverse));
  // reading the mechanism back: the names in order, the elements, and the matrices that connect species to reactions and atoms
  out.print_defaults(PrintOptions{}.fixed(0).with_sep(""));
  for (const auto &name : both.names()) out.write(name, " ");
  out.writeln("  (index of O = ", both.index("O"), ")");
  for (const auto &element : both.elements()) out.write(element, " ");
  out.writeln("  elements");
  out.writeln("stoichiometry [reaction x species]  ", flat(both.stoichiometry()));
  out.writeln("composition   [species x element]   ", flat(both.composition()));
  out.print_defaults(PrintOptions{}.sci(4).with_sep(""));
  out.writeln("has molar masses: ", both.has_molar_masses() ? "yes" : "no", "   molar masses (kg/mol) ", std::vector<double>{flat(both.molar_masses())[0], flat(both.molar_masses())[1], flat(both.molar_masses())[2]});
}
