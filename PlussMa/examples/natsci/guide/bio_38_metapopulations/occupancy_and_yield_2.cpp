#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace biology = natsci::biology;
namespace dynamics = natsci::common::dynamics;
namespace ecology = biology::population::ecology;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // four patches on a line; connectivity[i][j] says how strongly occupied patch j seeds patch i. Patch 3 is isolated from the rest
  const auto near = mat({{0.0, 0.8, 0.2, 0.0}, {0.8, 0.0, 0.8, 0.0}, {0.2, 0.8, 0.0, 0.05}, {0.0, 0.0, 0.05, 0.0}});
  const auto capacity = ecology::metapopulation_capacity(near);
  out.writeln("metapopulation capacity (largest eigenvalue) = ", flat(capacity)[0]);
  for (double e : {0.6, 1.2, 2.0}) {
    const auto rate = [&](const pluss::Series &p) { return ecology::patch_occupancy_rate(p, near, e); };
    out.writeln("extinction ", e, ": occupancy after 300 time units ", flat(dynamics::simulate(rate, vec({0.5, 0.5, 0.5, 0.5}), 0.0, 300.0, 6000)));
  }
}
