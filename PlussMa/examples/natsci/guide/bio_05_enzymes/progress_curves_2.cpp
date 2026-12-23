#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace enzymes = biology::systems::enzymes;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // progress curves for four starting substrate concentrations at once: the closed form takes arrays for S0
  const auto t = vec({1.0, 2.0, 4.0, 8.0});
  const double vmax = 0.25, km = 1.0;
  for (double s0 : {0.5, 2.0, 5.0, 10.0}) {
    out.writeln("S0 = ", s0, ": substrate left at t = 1, 2, 4, 8 is ", flat(enzymes::integrated_michaelis_menten(t, s0, vmax, km)));
  }
  // lanes of S0 and time together
  out.writeln("S0 = 1, 3, 9 at t = 4 each: ", flat(enzymes::integrated_michaelis_menten(vec({4.0, 4.0, 4.0}), vec({1.0, 3.0, 9.0}), vmax, km)));
}
