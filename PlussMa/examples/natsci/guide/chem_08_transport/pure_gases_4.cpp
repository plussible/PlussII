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
  // a polar species is refused: water has a dipole of 6.2e-30 C m
  try {
    auto bad = gases();
    bad.push_back({"H2O", 2, 572.4, 2.605, 6.2e-30, 4.0, 18.015e-3});
    tr::GasTransport model(bad, vec({300.0}));
  } catch (const pluss::Error &e) {
    out.writeln("polar species : ", e.message());
  }
  try {
    auto bad = gases();
    bad[0].diameter_angstrom = 0.0;
    tr::GasTransport model(bad, vec({300.0}));
  } catch (const pluss::Error &e) {
    out.writeln("bad data      : ", e.message());
  }
}
