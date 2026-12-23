#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace pd = chemistry::polymer_dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // the hydrodynamic-interaction matrix of a four-bead chain at h* = 0.2: ones on the diagonal, sqrt(2) h* / sqrt|n - m| off it
  const auto h = pd::zimm_hydrodynamic_matrix(4, 0.2);
  for (int i = 0; i < 4; ++i) out.writeln("H row ", i, "  ", h.select(0, i));
  // the smallest eigenvalues of H A for a chain of 50 beads, in units zeta b^2 / (3 kT) = 1, at three interaction strengths
  for (const double hs : {0.0, 0.15, 0.25}) out.writeln("h* = ", hs, "   lambda_1..4 ", pd::zimm_eigenvalues(50, hs).slice(-1, 1, 5, 1));
  // with hs = 0 the spectrum is the Rouse spectrum
  out.writeln("Rouse            lambda_1..4 ", pd::rouse_eigenvalues(50).slice(-1, 1, 5, 1));
}
