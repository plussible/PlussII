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
  // air as 78 % N2, 21 % O2 and 1 % Ar by mole; helium and hydrogen are absent
  const auto air = vec({0.78, 0.21, 0.01, 0.0, 0.0});
  out.writeln("air viscosity (micro Pa s)        ", flat(model.mixture_viscosity(sp, air).mul(1e6)));
  out.writeln("air conductivity (mW / m / K)     ", flat(model.mixture_conductivity(sp, air).mul(1e3)));
  // a hydrogen-nitrogen mixture across composition: x_H2 = 0.1 ... 0.9 on a leading axis
  std::vector<double> rows;
  for (double x : {0.1, 0.3, 0.5, 0.7, 0.9}) { rows.push_back(1.0 - x); rows.push_back(0.0); rows.push_back(0.0); rows.push_back(0.0); rows.push_back(x); }
  const auto mix = mat(rows, 5, 5);
  const auto sp5 = model.species_properties(vec({300.0, 300.0, 300.0, 300.0, 300.0}), mat(std::vector<double>{3.5, 3.5, 2.5, 2.5, 3.5, 3.5, 3.5, 2.5, 2.5, 3.5, 3.5, 3.5, 2.5, 2.5, 3.5, 3.5, 3.5, 2.5, 2.5, 3.5, 3.5, 3.5, 2.5, 2.5, 3.5}, 5, 5));
  out.writeln("x(H2)                        ", std::vector<double>{0.1, 0.3, 0.5, 0.7, 0.9});
  out.writeln("viscosity (micro Pa s)       ", flat(model.mixture_viscosity(sp5, mix).mul(1e6)));
  out.writeln("conductivity (mW / m / K)    ", flat(model.mixture_conductivity(sp5, mix).mul(1e3)));
}
