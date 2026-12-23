#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace qc = pluss::ma::natsci::chemistry::quantum;

static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// A model molecule with two atomic orbitals. S is the overlap of the orbitals, h the one-electron (kinetic + nuclear attraction)
// matrix, eri[p][q][r][s] the two-electron repulsion integrals (pq|rs), and e_nuc the repulsion of the nuclei.
static qc::AoIntegrals model() {
  return {
      pluss::series::make({{1.0, 0.2}, {0.2, 1.0}}),
      pluss::series::make({{-1.2, -0.25}, {-0.25, -0.4}}),
      pluss::series::make(std::vector<double>{0.53, 0.06, 0.06, 0.29, 0.06, 0.0125, 0.0125, 0.01,
                                              0.06, 0.0125, 0.0125, 0.01, 0.29, 0.01, 0.01, 0.25},
                          {2, 2, 2, 2}),
      pluss::series::make(0.7),
  };
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  // the nuclear repulsion enters as a constant: three geometries share the orbitals but have different nuclear energies
  auto m = model();
  m.nuclear_energy = pluss::series::make(std::vector<double>{0.5, 0.7, 1.2}, {3});
  const auto r = qc::rhf(m, 2);
  out.writeln("nuclear energy ", flat(m.nuclear_energy));
  out.writeln("total energy   ", flat(r.total_energy));
  out.writeln("converged      ", flat(r.converged.to(pluss::ScalarType::Float64)));
  // three different one-electron matrices (the nuclei moved): the lanes are solved independently
  const auto h0 = model().core;
  const auto shift = pluss::series::make({{0.08, -0.03}, {-0.03, 0.04}});
  const auto cores = h0.unsqueeze(0).unite({h0.add(shift).unsqueeze(0), h0.sub(shift).unsqueeze(0)}, 0);
  auto m2 = model();
  m2.core = cores;
  const auto r2 = qc::rhf(m2, 2);
  out.writeln("energies for three cores ", flat(r2.total_energy));
  out.writeln("lowest orbital energies  ", flat(r2.orbital_energy.select(-1, 0)));
}
