#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace genetics = biology::genetics;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the Moran process at several population sizes: takeover chance of a lone mutant with r = 1.1, and the steps until one type is left
  for (std::int64_t n : {10, 20, 40, 80}) {
    const auto chain = genetics::absorption(genetics::moran_transition(n, 1.1));
    const auto neutral = genetics::absorption(genetics::moran_transition(n, 1.0));
    out.writeln("N = ", n, ": takeover chance ", (chain.fixation).reshape({-1}).select(0, 1).item<double>(), " (neutral ", 1.0 / n, "), steps to absorption ", (chain.time).reshape({-1}).select(0, 1).item<double>(), " (neutral ", (neutral.time).reshape({-1}).select(0, 1).item<double>(), ")");
  }
}
