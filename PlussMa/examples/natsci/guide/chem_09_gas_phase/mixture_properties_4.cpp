#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <functional>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace kinetics = chemistry::kinetics;
namespace reactor = chemistry::reactor;
namespace thermo = chemistry::thermo;
using chemistry::thermo::SpeciesData;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

static SpeciesData species(const char *name, std::vector<std::pair<std::string, double>> atoms, double mass, double t_min, double t_mid, double t_max,
                           std::array<double, 7> low, std::array<double, 7> high) {
  SpeciesData s;
  s.name = name; s.composition = std::move(atoms); s.molar_mass = mass; s.t_min = t_min; s.t_mid = t_mid; s.t_max = t_max; s.low = low; s.high = high;
  return s;
}

// hydrogen and oxygen with the radicals H, O and OH, products H2O, and an argon bath
static std::vector<SpeciesData> gases() {
  return {
      species("H2", {{"H", 2}}, 2.016e-3, 200, 1000, 3500, {2.34433112, 7.98052075e-03, -1.9478151e-05, 2.01572094e-08, -7.37611761e-12, -917.935173, 0.683010238},
              {3.3372792, -4.94024731e-05, 4.99456778e-07, -1.79566394e-10, 2.00255376e-14, -950.158922, -3.20502331}),
      species("H", {{"H", 1}}, 1.008e-3, 200, 1000, 3500, {2.5, 7.05332819e-13, -1.99591964e-15, 2.30081632e-18, -9.27732332e-22, 2.54736599e+04, -0.446682853},
              {2.50000001, -2.30842973e-11, 1.61561948e-14, -4.73515235e-18, 4.98197357e-22, 2.54736599e+04, -0.446682914}),
      species("O", {{"O", 1}}, 15.999e-3, 200, 1000, 3500, {3.1682671, -3.27931884e-03, 6.64306396e-06, -6.12806624e-09, 2.11265971e-12, 2.91222592e+04, 2.05193346},
              {2.56942078, -8.59741137e-05, 4.19484589e-08, -1.00177799e-11, 1.22833691e-15, 2.92175791e+04, 4.78433864}),
      species("O2", {{"O", 2}}, 31.998e-3, 200, 1000, 3500, {3.78245636, -2.99673416e-03, 9.84730201e-06, -9.68129509e-09, 3.24372837e-12, -1063.94356, 3.65767573},
              {3.28253784, 1.48308754e-03, -7.57966669e-07, 2.09470555e-10, -2.16717794e-14, -1088.45772, 5.45323129}),
      species("OH", {{"O", 1}, {"H", 1}}, 17.007e-3, 200, 1000, 3500, {3.99201543, -2.40131752e-03, 4.61793841e-06, -3.88113333e-09, 1.3641147e-12, 3615.08056, -0.103925458},
              {3.09288767, 5.48429716e-04, 1.26505228e-07, -8.79461556e-11, 1.17412376e-14, 3858.657, 4.4766961}),
      species("H2O", {{"H", 2}, {"O", 1}}, 18.015e-3, 200, 1000, 3500, {4.19864056, -2.0364341e-03, 6.52040211e-06, -5.48797062e-09, 1.77197817e-12, -3.02937267e+04, -0.849032208},
              {3.03399249, 2.17691804e-03, -1.64072518e-07, -9.7041987e-11, 1.68200992e-14, -3.00042971e+04, 4.9667701}),
      species("AR", {{"Ar", 1}}, 39.95e-3, 300, 1000, 5000, {2.5, 0, 0, 0, 0, -745.375, 4.366}, {2.5, 0, 0, 0, 0, -745.375, 4.366})};
}

// a reaction A + B <=> C + D (or with a third body M) with its Arrhenius coefficients in cm, mol, s, cal
static kinetics::ReactionSpec reaction(std::map<std::string, double> in, std::map<std::string, double> products, double a, double b, double ea, bool third = false,
                                       std::map<std::string, double> efficiencies = {}) {
  kinetics::ReactionSpec r;
  r.reactants = std::move(in); r.products = std::move(products); r.a = a; r.b = b; r.ea = ea;
  if (third) { r.type = kinetics::Type::ThreeBody; r.efficiencies = std::move(efficiencies); }
  return r;
}

// the chain-branching core of hydrogen combustion plus the recombination steps that end the chains
static kinetics::Mechanism hydrogen() {
  return kinetics::Mechanism(gases(),
      {reaction({{"H", 1}, {"O2", 1}}, {{"O", 1}, {"OH", 1}}, 2.65e16, -0.6707, 17041.0),
       reaction({{"O", 1}, {"H2", 1}}, {{"H", 1}, {"OH", 1}}, 3.87e4, 2.7, 6260.0),
       reaction({{"OH", 1}, {"H2", 1}}, {{"H", 1}, {"H2O", 1}}, 2.16e8, 1.51, 3430.0),
       reaction({{"OH", 2}}, {{"O", 1}, {"H2O", 1}}, 3.57e4, 2.4, -2110.0),
       reaction({{"H", 1}, {"OH", 1}}, {{"H2O", 1}}, 2.2e22, -2.0, 0.0, true, {{"H2", 0.73}, {"H2O", 3.65}, {"AR", 0.38}}),
       reaction({{"H", 2}}, {{"H2", 1}}, 1.0e18, -1.0, 0.0, true, {{"H2", 0.0}, {"H2O", 0.0}, {"AR", 0.63}}),
       reaction({{"O", 2}}, {{"O2", 1}}, 1.2e17, -1.0, 0.0, true, {{"H2", 2.4}, {"H2O", 15.4}, {"AR", 0.83}}),
       reaction({{"O", 1}, {"H", 1}}, {{"OH", 1}}, 5.0e17, -1.0, 0.0, true, {{"H2", 2.0}, {"H2O", 6.0}, {"AR", 0.7}})},
      vec({300.0}), kinetics::Units::cgs_cal());
}

static void attempt(OutputEngine &out, const char *label, const std::function<void()> &call) {
  try { call(); out.writeln(label, "  no error"); } catch (const pluss::Error &e) { out.writeln(label, "  ", e.message()); }
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto mech = hydrogen();
  const thermo::IdealGas gas(mech);
  const auto t = vec({800.0});
  // mass fractions of 2 H2 + O2 + 7 Ar (species order H2, H, O, O2, OH, H2O, AR) next to the percentages and mole fractions a user may type by mistake
  const auto good = vec({0.0128, 0.0, 0.0, 0.1014, 0.0, 0.0, 0.8858}).reshape({1, 7});
  const auto percent = vec({20.0, 0.0, 0.0, 10.0, 0.0, 0.0, 70.0}).reshape({1, 7});
  out.writeln("mean molar mass from mass fractions    ", flat(gas.mean_molar_mass(good)));
  attempt(out, "percentages instead of fractions: ", [&] { (void)gas.mean_molar_mass(percent); });
  // mole fractions are not mass fractions: this sums to one, so it is accepted, and describes a different gas
  const auto mole = vec({0.2, 0.0, 0.0, 0.1, 0.0, 0.0, 0.7}).reshape({1, 7});
  out.writeln("mole fractions read as mass fractions  ", flat(gas.mean_molar_mass(mole)), "  (the mixture itself has 0.0316)");
  attempt(out, "temperature below the data:      ", [&] { (void)gas.properties(vec({250.0}), good); });
  attempt(out, "one temperature, two mixtures:   ", [&] { (void)gas.properties(vec({800.0}), good.unite(std::vector<pluss::Series>{good}, 0)); });
  attempt(out, "float32 against a float64 model: ", [&] { (void)gas.properties(t.to(pluss::ScalarType::Float32), good.to(pluss::ScalarType::Float32)); });
}
