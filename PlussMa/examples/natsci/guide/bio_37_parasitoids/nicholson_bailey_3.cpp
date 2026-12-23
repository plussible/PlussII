#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace maps = biology::population::maps;
namespace parasitoid = biology::population::parasitoid;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // eight patches on a ring, each running a chaotic Ricker map (r = 2.8); a fraction d of each patch's offspring disperses equally to its two neighbours
  const auto local = [](const pluss::Series &n) { return maps::ricker(n, 2.8); };
  const auto start = vec({0.2, 0.5, 0.9, 1.4, 0.3, 0.7, 1.1, 0.4});
  for (double d : {0.02, 0.5}) {
    auto n = start;
    for (int t = 0; t < 600; ++t) n = parasitoid::ring_step(local, n, d);
    out.writeln("dispersal ", d, ": spread across patches ", flat(parasitoid::synchrony(n))[0], ", patch densities ", flat(n));
  }
}
