#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace genetics = biology::genetics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // heterozygote advantage: AA 1 - s, Aa 1, aa 1 - t. Three environments in one batch, started from rare and from common A
  const auto s = vec({0.1, 0.2, 0.3}), t = vec({0.3, 0.2, 0.1});
  genetics::Fitness w; w.aa = s.neg().add(1.0); w.ab = 1.0; w.bb = t.neg().add(1.0);
  auto low = vec({0.05, 0.05, 0.05}), high = vec({0.95, 0.95, 0.95});
  for (int g = 0; g < 300; ++g) { low = genetics::expected_next(low, w); high = genetics::expected_next(high, w); }
  out.writeln("predicted equilibrium t/(s + t) = ", flat(genetics::heterozygote_advantage_equilibrium(s, t)));
  out.writeln("from a rare start after 300 generations   = ", flat(low));
  out.writeln("from a common start after 300 generations = ", flat(high));
  out.writeln("mean fitness at the equilibrium = ", flat(genetics::mean_fitness(low, w)));
}
