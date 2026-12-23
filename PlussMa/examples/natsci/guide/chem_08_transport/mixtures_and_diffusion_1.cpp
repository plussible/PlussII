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
  const tr::GasTransport model(gases(), vec({300.0}));
  // binary diffusion coefficients at 300 K, per pascal: matrix [S, S]; divide by the pressure to get m^2/s
  const auto d1 = model.binary_diffusion(vec({300.0}));          // [1, S, S] at 1 Pa
  const auto d = d1.div(101325.0).mul(1e4);                       // cm^2/s at 1 atm
  out.writeln("species N2, O2, Ar, He, H2; D (cm^2/s) at 1 atm and 300 K, row N2: ", flat(d.select(-2, 0)));
  out.writeln("row He:                                                            ", flat(d.select(-2, 3)));
  // the matrix is symmetric, and the temperature exponent is close to 3/2 over the exponent of the collision integral
  out.writeln("D(N2, O2) = D(O2, N2): ", std::vector<double>{flat(d.select(-2, 0).select(-1, 1))[0], flat(d.select(-2, 1).select(-1, 0))[0]});
  const auto t = vec({300.0, 600.0, 1200.0});
  const auto dt = model.binary_diffusion(t).div(101325.0).mul(1e4);
  out.writeln("D(N2, O2) at 300, 600, 1200 K (cm^2/s): ", flat(dt.select(-2, 0).select(-1, 1)));
  // pressure scaling: the same pair at 1, 10 and 100 atm
  out.writeln("D(N2, O2) at 1, 10, 100 atm, 300 K (cm^2/s): ", flat(d1.select(-2, 0).select(-1, 1).div(vec({1.0, 10.0, 100.0}).mul(101325.0)).mul(1e4)));
}
