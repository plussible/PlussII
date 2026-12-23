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
  const auto t = vec({300.0, 300.0, 300.0});
  const auto cp = mat({3.5, 3.5, 2.5, 2.5, 3.5, 3.5, 3.5, 2.5, 2.5, 3.5, 3.5, 3.5, 2.5, 2.5, 3.5}, 3, 5);
  const auto sp = model.species_properties(t, cp);
  const auto p = vec({101325.0, 101325.0, 101325.0});
  // diffusion of each species through a mixture of N2 (x = 0.7), O2, and a small amount of H2 at three H2 levels
  const auto x = mat({0.70, 0.30, 0.0, 0.0, 1e-6, 0.69, 0.30, 0.0, 0.0, 0.01, 0.65, 0.30, 0.0, 0.0, 0.05}, 3, 5);
  const auto dm = model.mixture_diffusion(sp, x, p);
  out.writeln("H2 in the mixture, x(H2) = 1e-6, 0.01, 0.05 (cm^2/s) ", flat(dm.select(-1, 4).mul(1e4)));
  out.writeln("N2 in the mixture (cm^2/s)                           ", flat(dm.select(-1, 0).mul(1e4)));
  const auto dc = model.mixture_diffusion_chemkin(sp, x, p);
  out.writeln("H2, chemkin-weighted form (cm^2/s)                   ", flat(dc.select(-1, 4).mul(1e4)));
  out.writeln("N2, chemkin-weighted form (cm^2/s)                   ", flat(dc.select(-1, 0).mul(1e4)));
}
