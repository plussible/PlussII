#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace diffusion = biology::biophysics::diffusion;
namespace spatial = biology::spatial;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // a puff of molecules released at one point spreads as a Gaussian. Concentration (per unit volume, one molecule released) at distances from the release point, D = 1, in 1, 2 and 3 dimensions
  const auto r2 = vec({0.0, 1.0, 4.0, 9.0});
  for (double t : {0.5, 2.0}) {
    out.writeln("time ", t, ": distance^2 ", flat(r2));
    for (int dims = 1; dims <= 3; ++dims) out.writeln("    ", dims, " dimension(s): ", flat(diffusion::heat_kernel(r2, 1.0, t, dims)));
  }
}
