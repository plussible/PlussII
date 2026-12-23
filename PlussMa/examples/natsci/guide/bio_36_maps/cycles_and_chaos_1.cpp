#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace maps = biology::population::maps;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the Ricker map x -> x exp(r (1 - x)) for five growth rates, all started at 0.2 and run in one call
  const auto r = vec({1.5, 2.2, 2.55, 2.8, 3.0});
  const auto f = [&](const pluss::Series &x) { return maps::ricker(x, r); };
  const auto start = vec({0.2, 0.2, 0.2, 0.2, 0.2});
  const auto orbit = maps::attractor(f, start, 2000, 64);     // after 2000 discarded steps keep 64 iterates per growth rate
  out.writeln("growth rates r        = ", flat(r));
  out.writeln("detected period       = ", flat(maps::detect_period(orbit, 16, 1e-6)), "  (0 means no period up to 16)");
  out.writeln("last iterate          = ", flat(orbit.select(-1, 63)));
}
