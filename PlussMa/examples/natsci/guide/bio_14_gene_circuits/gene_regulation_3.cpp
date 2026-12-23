#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace gene = systems::gene_networks;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the Goodwin oscillator: a protein represses its own gene through a chain of two delays. Oscillations need a steep enough repression (Hill coefficient n)
  for (double n : {4.0, 8.0, 12.0}) {
    const auto rate = [&](const pluss::Series &s) { return gene::goodwin_rate(s, 1.0, 0.1, 0.1, n); };
    auto s = vec({0.5, 0.5, 0.5});
    s = dynamics::simulate(rate, s, 0.0, 600.0, 12000);
    double lo = 1e9, hi = -1e9;
    for (int k = 0; k < 300; ++k) { s = dynamics::simulate(rate, s, 0.0, 1.0, 20); const double z = flat(s)[2]; lo = std::min(lo, z); hi = std::max(hi, z); }
    out.writeln("Hill coefficient ", n, ": the repressor settles to the range [", lo, ", ", hi, "]");
  }
}
