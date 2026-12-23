#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <functional>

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

static void attempt(OutputEngine &out, const char *label, const std::function<void()> &call) {
  try { call(); out.writeln(label, "  no error"); } catch (const pluss::Error &e) { out.writeln(label, "  ", e.message()); }
}

static kinetics::ReactionSpec recombination(double a, const std::string &product = "O2") {
  kinetics::ReactionSpec r;
  r.reactants = {{"O", 2}};
  r.products = {{product, 1}};
  r.type = kinetics::Type::ThreeBody;
  r.a = a;
  r.b = -1.0;
  return r;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(4).with_sep(""));
  const auto t = vec({2000.0});
  const auto c = vec({1.0, 2.0, 30.0}).reshape({1, 3});
  // 1.2e17 is a centimetre-mole-second number: given with the default SI units it is read as 1.2e17 m^6 mol^-2 s^-1
  const kinetics::Mechanism right(gases(), {recombination(1.2e17)}, vec({300.0}), kinetics::Units::cgs_cal());
  const kinetics::Mechanism wrong(gases(), {recombination(1.2e17)}, vec({300.0}));
  out.writeln("k_f with the right units  ", flat(right.forward_rate_constants(t, c)));
  out.writeln("k_f with SI units assumed ", flat(wrong.forward_rate_constants(t, c)));
  // a reaction may only name species the mechanism contains, with a positive pre-exponential factor
  attempt(out, "unknown product:      ", [&] { kinetics::Mechanism(gases(), {recombination(1.2e17, "O3")}, vec({300.0}), kinetics::Units::cgs_cal()); });
  attempt(out, "negative A:           ", [&] { kinetics::Mechanism(gases(), {recombination(-1.0)}, vec({300.0}), kinetics::Units::cgs_cal()); });
  // temperatures outside the thermodynamic data are refused rather than extrapolated
  attempt(out, "5000 K:               ", [&] { (void)right.equilibrium_constants(vec({5000.0})); });
  attempt(out, "100 K:                ", [&] { (void)right.equilibrium_constants(vec({100.0})); });
}
