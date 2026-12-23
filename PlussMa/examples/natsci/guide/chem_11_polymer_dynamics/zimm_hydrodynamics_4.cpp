#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace pd = chemistry::polymer_dynamics;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the interaction parameter has to stay below the value at which the hydrodynamic matrix stops being positive definite
  for (const double hs : {0.5, 1.0}) {
    try {
      out.writeln("h* = ", hs, "  D N zeta / kT = ", pd::zimm_diffusion(30, hs, 1.0, 1.0) * 30.0);
    } catch (const pluss::Error &e) { out.writeln("h* = ", hs, "  ", e.message()); }
  }
  try { (void)pd::zimm_eigenvalues(30, -0.1); } catch (const pluss::Error &e) { out.writeln("negative h*: ", e.message()); }
  try { (void)pd::zimm_relaxation_times(30, 0.15, 0.0, 1.0, 1.0); } catch (const pluss::Error &e) { out.writeln("zero friction: ", e.message()); }
}
