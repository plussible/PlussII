#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace tr = pluss::ma::natsci::chemistry::transport;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::vector<double> v, std::int64_t r, std::int64_t c) { return pluss::make_series(v, {r, c}).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// Lennard-Jones data: geometry (0 atom, 1 linear), well depth / k_B in K, diameter in angstrom, dipole, rotational relaxation, molar mass in kg/mol
static std::vector<tr::SpeciesData> gases() {
  return {{"N2", 1, 97.53, 3.621, 0.0, 4.0, 28.014e-3},  {"O2", 1, 107.4, 3.458, 0.0, 3.8, 31.998e-3},
          {"Ar", 0, 136.5, 3.330, 0.0, 0.0, 39.948e-3},  {"He", 0, 10.2, 2.576, 0.0, 0.0, 4.0026e-3},
          {"H2", 1, 38.0, 2.920, 0.0, 280.0, 2.016e-3}};
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  const tr::GasTransport model(gases(), vec({300.0}));
  const auto cp = vec({3.5, 3.5, 2.5, 2.5, 3.5});
  const auto sp = model.species_properties(vec({300.0}), cp);
  // conductivity of a monatomic gas against its viscosity: lambda = (15/4) (R / M) eta, the Eucken relation for atoms
  const double r = 8.31446261815324;
  const auto eucken = sp.viscosity.mul(3.75 * r).div(model.molar_masses());
  out.writeln("species                     N2, O2, Ar, He, H2");
  out.writeln("conductivity (mW / m / K)   ", flat(sp.conductivity.mul(1e3)));
  out.writeln("monatomic estimate          ", flat(eucken.mul(1e3)));
  out.writeln("ratio                       ", flat(sp.conductivity.div(eucken)));
  // the effect of the heat capacity: giving N2 extra internal degrees of freedom (cp/R = 4.5 at high temperature)
  const auto hot = model.species_properties(vec({300.0}), vec({4.5, 3.5, 2.5, 2.5, 3.5}));
  out.writeln("N2 conductivity with cp/R = 3.5 and 4.5 (mW / m / K) ", std::vector<double>{flat(sp.conductivity)[0] * 1e3, flat(hot.conductivity)[0] * 1e3});
}
