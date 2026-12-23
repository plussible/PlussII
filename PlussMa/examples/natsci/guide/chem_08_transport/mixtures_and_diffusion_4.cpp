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
  // mass fractions of a hydrogen-nitrogen mixture (10 % H2 by mass) fed as if they were mole fractions
  const auto mass = vec({0.9, 0.0, 0.0, 0.0, 0.1});
  const auto mole = model.mole_fractions(mass);
  out.writeln("mole fractions from mass fractions : ", flat(mole));
  out.writeln("viscosity with the right fractions : ", flat(model.mixture_viscosity(sp, mole).mul(1e6)));
  out.writeln("viscosity with mass used as mole   : ", flat(model.mixture_viscosity(sp, mass).mul(1e6)));
  // the stored binary diffusion is at one pascal: it is large until divided by the pressure
  out.writeln("D(N2, O2) stored (m^2/s)           : ", flat(model.binary_diffusion(vec({300.0})).select(-2, 0).select(-1, 1)));
}
