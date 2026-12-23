#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace kinetics = chemistry::kinetics;
namespace reactor = chemistry::reactor;
using chemistry::thermo::SpeciesData;
namespace common = pluss::ma::natsci::common;
static double gas_constant() { return common::constants::codata2022::molar_gas_constant.measurement.value().si_value(); }  // J/(mol K)
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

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

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(5).with_sep(""));
  const auto mech = oxygen();
  const double total = 101325.0 / (gas_constant() * 3400.0);
  const auto y0 = reactor::make_state(vec({3400.0}), vec({0.2 * total, 0.0, 0.8 * total}).reshape({1, 3}));
  const std::vector<double> times = {0.0, 1e-4, 1e-3, 1e-2, 1.0};
  const auto path = reactor::trajectory(mech, y0, times);
  // an adiabatic, rigid vessel conserves the internal energy density and the number of atoms of each element, while the pressure follows the temperature and the mole count
  for (std::size_t i = 0; i < times.size(); ++i) {
    const auto state = path.select(0, static_cast<std::int64_t>(i));
    out.writeln("t = ", times[i], "  energy density ", reactor::internal_energy_density(mech, state).reshape({-1}).select(0, 0).item<double>(), "  atoms O, Ar ", reactor::element_totals(mech, state), "  p ", reactor::pressure(state).reshape({-1}).select(0, 0).item<double>());
  }
  // at the end of the run the reaction has relaxed to equilibrium: [O2] = K_c [O]^2 at the final temperature
  const auto last = path.select(0, static_cast<std::int64_t>(times.size() - 1));
  const double t_end = reactor::temperature(last).reshape({-1}).select(0, 0).item<double>();
  const auto c = reactor::concentrations(last);
  const double kc = (mech.equilibrium_constants(vec({t_end}))).reshape({-1}).select(0, 0).item<double>();
  out.writeln("final temperature   ", t_end);
  out.writeln("[O2]                ", c.select(-1, 0).reshape({-1}).select(0, 0).item<double>());
  out.writeln("K_c [O]^2           ", kc * std::pow(c.select(-1, 1).reshape({-1}).select(0, 0).item<double>(), 2.0));
}
