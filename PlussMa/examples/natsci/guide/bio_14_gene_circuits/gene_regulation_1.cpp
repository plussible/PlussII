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
  // a genetic toggle switch: two genes that repress each other. Start from five different expression levels and see where each ends up
  const auto start = vec({0.1, 3.0, 2.0, 2.0, 3.0, 0.1, 1.0, 1.1, 1.1, 1.0}).reshape({5, 2});
  const auto rate = [](const pluss::Series &s) { return gene::toggle_switch_rate(s, 5.0, 5.0, 2.0, 2.0); };
  const auto end = dynamics::simulate(rate, start, 0.0, 60.0, 3000);
  out.writeln("start (u, v) per row = ", flat(start));
  out.writeln("end   (u, v) per row = ", flat(end));
}
