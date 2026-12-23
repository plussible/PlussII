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
  // O + O (+M) <=> O2 (+M) as a pressure-dependent reaction: a high-pressure limit (cm^3 mol^-1 s^-1), a low-pressure limit (cm^6 mol^-2 s^-1)
  // and, for the Troe form, four broadening parameters. The numbers are illustrative.
  const auto falloff = [&](bool troe) {
    kinetics::ReactionSpec r;
    r.reactants = {{"O", 2}};
    r.products = {{"O2", 1}};
    r.type = kinetics::Type::Falloff;
    r.a = 1e10;  r.b = 0.0;  r.ea = 0.0;
    r.a_low = 1.2e17;  r.b_low = -1.0;  r.ea_low = 0.0;
    r.troe = troe;
    r.troe_params = {0.7, 100.0, 1000.0, 3000.0};
    return kinetics::Mechanism(gases(), {r}, vec({300.0}), kinetics::Units::cgs_cal());
  };
  const auto lindemann = falloff(false), troe = falloff(true);
  // the effective bimolecular rate constant at 1000 K as the bath gets denser: [AR] from 0.01 to 10000 mol/m^3 with a little O and O2
  const std::vector<double> argon = {0.01, 1.0, 100.0, 1e4, 1e6};
  std::vector<double> rows;
  for (const double ar : argon) for (const double x : {1e-3, 1e-3, ar}) rows.push_back(x);
  const auto c = vec(rows).reshape({5, 3});
  const auto t = vec(std::vector<double>(5, 1000.0));
  out.writeln("[AR] (mol/m^3)         ", argon);
  out.writeln("Lindemann k (m^3/mol/s) ", flat(lindemann.forward_rate_constants(t, c)));
  out.writeln("Troe k      (m^3/mol/s) ", flat(troe.forward_rate_constants(t, c)));
  out.writeln("high-pressure limit     ", 1e10 * 1e-6);
}
