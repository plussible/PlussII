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
  // reduced heat capacity cp/R of each species at 300 K: 3.5 for a linear molecule, 2.5 for an atom
  const auto cp = vec({3.5, 3.5, 2.5, 2.5, 3.5});
  const auto p = model.species_properties(vec({300.0}), cp);
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  out.writeln("species                      N2, O2, Ar, He, H2");
  out.writeln("viscosity (micro Pa s)       ", flat(p.viscosity.mul(1e6)));
  out.writeln("conductivity (mW / m / K)    ", flat(p.conductivity.mul(1e3)));
  // the same properties at three temperatures: a leading axis of temperatures gives [3, S]
  const auto q = model.species_properties(vec({300.0, 600.0, 1200.0}), mat({3.5, 3.5, 2.5, 2.5, 3.5, 3.5, 3.5, 2.5, 2.5, 3.5, 3.5, 3.5, 2.5, 2.5, 3.5}, 3, 5));
  out.writeln("N2 viscosity at 300, 600, 1200 K (micro Pa s) ", flat(q.viscosity.select(-1, 0).mul(1e6)));
  out.writeln("Ar viscosity at 300, 600, 1200 K (micro Pa s) ", flat(q.viscosity.select(-1, 2).mul(1e6)));
}
