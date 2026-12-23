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
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // the repressilator: three genes in a ring of repression. State (mRNA 1..3, protein 1..3); the first protein's range over time
  const auto rate = [](const pluss::Series &s) { return gene::repressilator_rate(s, 216.0, 0.216, 5.0, 2.0); };
  auto s = vec({0.0, 0.0, 0.0, 5.0, 0.0, 15.0});
  s = dynamics::simulate(rate, s, 0.0, 100.0, 10000);          // pass the transient
  double lo = 1e9, hi = -1e9; std::vector<double> peaks;
  double previous = 0.0, before = 0.0, t = 0.0;
  for (int k = 0; k < 600; ++k) {
    s = dynamics::simulate(rate, s, 0.0, 0.1, 20); t += 0.1;
    const double x = flat(s)[3];
    lo = std::min(lo, x); hi = std::max(hi, x);
    if (k >= 2 && previous > before && previous > x) peaks.push_back(t - 0.1);
    before = previous; previous = x;
  }
  out.writeln("protein 1 oscillates between ", lo, " and ", hi);
  out.writeln("times of its peaks: ", peaks);
  if (peaks.size() > 1) out.writeln("period = ", (peaks.back() - peaks.front()) / (peaks.size() - 1));
}
