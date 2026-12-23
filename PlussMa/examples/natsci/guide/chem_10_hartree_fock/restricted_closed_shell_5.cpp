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
  // one orbital with two electrons: E = 2 h + (pp|pp) + E_nuc. Track derivatives through the whole SCF.
  auto overlap = pluss::series::make(std::vector<double>{1.0}, {1, 1});
  auto core = pluss::series::make(std::vector<double>{-1.25}, {1, 1});
  auto eri = pluss::series::make(std::vector<double>{0.7}, std::vector<std::int64_t>{1, 1, 1, 1});
  auto nuclear = pluss::series::make(0.5);
  overlap.tracks_slope_(true);
  core.tracks_slope_(true);
  eri.tracks_slope_(true);
  nuclear.tracks_slope_(true);
  const auto r = qc::rhf({overlap, core, eri, nuclear}, 2);
  out.writeln("total energy ", flat(r.total_energy));
  r.total_energy.reverse();
  out.writeln("dE/dh          ", flat(core.sensitivity()));
  out.writeln("dE/d(pp|pp)    ", flat(eri.sensitivity()));
  out.writeln("dE/dE_nuc      ", flat(nuclear.sensitivity()));
  out.writeln("dE/dS          ", flat(overlap.sensitivity()));
}
