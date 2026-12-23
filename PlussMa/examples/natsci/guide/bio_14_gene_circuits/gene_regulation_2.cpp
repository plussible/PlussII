#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <algorithm>
#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

namespace gene = systems::gene_networks;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // the repressilator: three genes in a ring of repression. State (mRNA 1..3, protein 1..3); the first protein's range over time
  const auto rate = [](const pluss::Series &s) { return gene::repressilator_rate(s, 216.0, 0.216, 5.0, 2.0); };
  auto s = vec({0.0, 0.0, 0.0, 5.0, 0.0, 15.0});
  s = dynamics::simulate(rate, s, 0.0, 100.0, 10000);          // pass the transient
  std::vector<pluss::Series> frames;   // each step needs the one before, so the run is a loop; what it records is read with Series operations
  for (int k = 0; k < 600; ++k) {
    s = dynamics::simulate(rate, s, 0.0, 0.1, 20);
    frames.push_back(s.reshape({-1}).slice(0, 3, 4, 1));
  }
  const auto x = frames.front().unite(std::vector<pluss::Series>(frames.begin() + 1, frames.end()), 0);   // protein 1 after every 0.1
  out.writeln("protein 1 oscillates between ", x.amin(), " and ", x.amax());
  // a peak is a sample above both neighbours; the sample m was taken at time 0.1 (m + 1)
  const auto middle = x.slice(0, 1, 599, 1);
  const auto is_peak = middle.gt(x.slice(0, 0, 598, 1)).logical_and(middle.gt(x.slice(0, 2, 600, 1)));
  const auto peaks = pluss::series::arange(1, 599, 1, pluss::ScalarType::Float64).add(1.0).mul(0.1).masked_select(is_peak);
  out.writeln("times of its peaks: ", peaks);
  if (peaks.numel() > 1) out.writeln("period = ", peaks.select(0, peaks.numel() - 1).sub(peaks.select(0, 0)).div(static_cast<double>(peaks.numel() - 1)));
}
