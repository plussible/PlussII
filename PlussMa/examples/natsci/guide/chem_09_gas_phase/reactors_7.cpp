#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <functional>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace kinetics = chemistry::kinetics;
namespace reactor = chemistry::reactor;
using chemistry::thermo::SpeciesData;
namespace common = pluss::ma::natsci::common;
static double gas_constant() { return common::constants::codata2022::molar_gas_constant.measurement.value().si_value(); }  // J/(mol K)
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

static kinetics::Mechanism oxygen() {
  kinetics::ReactionSpec r;
  r.reactants = {{"O", 2}};
  r.products = {{"O2", 1}};
  r.type = kinetics::Type::ThreeBody;
  r.a = 1.2e17;
  r.b = -1.0;
  r.efficiencies = {{"AR", 0.83}};
  return kinetics::Mechanism(gases(), {r}, vec({300.0}), kinetics::Units::cgs_cal());
}

static void attempt(OutputEngine &out, const char *label, const std::function<void()> &call) {
  try { call(); out.writeln(label, "  no error"); } catch (const pluss::Error &e) { out.writeln(label, "  ", e.message()); }
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(4).with_sep(""));
  const auto mech = oxygen();
  const double total = 101325.0 / (gas_constant() * 3400.0);
  // two concentrations for a three-species mechanism: the state has the wrong width
  attempt(out, "two concentrations:     ", [&] {
    (void)reactor::integrate(mech, reactor::make_state(vec({3400.0}), vec({0.2 * total, 0.8 * total}).reshape({1, 2})), 1e-3);
  });
  // a temperature outside the thermodynamic data
  attempt(out, "starting at 4000 K:     ", [&] {
    (void)reactor::integrate(mech, reactor::make_state(vec({4000.0}), vec({0.2 * total, 0.0, 0.8 * total}).reshape({1, 3})), 1e-3);
  });
  // the same gas written per cubic centimetre instead of per cubic metre looks almost inert: the rates scale with the concentrations
  const auto per_cm3 = reactor::make_state(vec({3400.0}), vec({0.2 * total * 1e-6, 0.0, 0.8 * total * 1e-6}).reshape({1, 3}));
  const auto stalled = reactor::integrate(mech, per_cm3, 1e-3);
  out.writeln("per-cm^3 concentrations: pressure ", flat(reactor::pressure(per_cm3))[0], " Pa, [O] after 1 ms = ", flat(reactor::concentrations(stalled.y).select(-1, 1))[0]);
  // an ignition-delay search needs a sampled temperature path of at least three points
  attempt(out, "two sampled points:     ", [&] { (void)reactor::max_slope_time({0.0, 1.0}, vec({1000.0, 1100.0})); });
}
