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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the collision integrals depend only on the reduced temperature T* = T / (epsilon / k_B)
  const auto tstar = vec({0.5, 1.0, 2.0, 5.0, 10.0, 50.0});
  out.writeln("reduced temperature  ", flat(tstar));
  out.writeln("omega(2,2)*          ", flat(tr::omega22(tstar)));
  out.writeln("omega(1,1)*          ", flat(tr::omega11(tstar)));
  // viscosity of argon over temperature, and the exponent in eta ~ T^n between neighbours
  const tr::GasTransport model(gases(), vec({300.0}));
  const auto t = vec({200.0, 400.0, 800.0, 1600.0});
  const auto cp = mat({2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5, 2.5}, 4, 5);
  const auto eta = model.species_properties(t, cp).viscosity.select(-1, 2);
  out.writeln("argon viscosity at 200, 400, 800, 1600 K (micro Pa s) ", flat(eta.mul(1e6)));
  const auto v = flat(eta);
  out.writeln("local exponent between neighbours                      ", std::vector<double>{std::log2(v[1] / v[0]), std::log2(v[2] / v[1]), std::log2(v[3] / v[2])});
}
