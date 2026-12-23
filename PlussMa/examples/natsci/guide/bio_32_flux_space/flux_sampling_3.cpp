#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace metabolism = biology::metabolism;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
// metabolites A, B, C; reactions: 0 uptake -> A, 1 A -> B, 2 A -> C, 3 C -> B, 4 B -> biomass
static metabolism::Network bypass() {
  metabolism::Network net;
  net.stoichiometry = mat({{1.0, -1.0, -1.0, 0.0, 0.0}, {0.0, 1.0, 0.0, 1.0, -1.0}, {0.0, 0.0, 1.0, -1.0, 0.0}});
  net.lower = vec({0.0, 0.0, 0.0, 0.0, 0.0});
  net.upper = vec({10.0, 6.0, 100.0, 8.0, 100.0});
  return net;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a network whose bounds cannot be met has nothing to sample: the biomass flux is required to be at least 20, but uptake is limited to 10
  metabolism::Network blocked = bypass();
  blocked.lower = vec({0.0, 0.0, 0.0, 0.0, 20.0});
  try {
    metabolism::sample_fluxes(blocked, 2, 50, 5, 1);
  } catch (const pluss::Error &e) {
    out.writeln("infeasible network: ", e.message());
  }
  try {
    metabolism::sample_fluxes(bypass(), 0, 50, 5, 1);
  } catch (const pluss::Error &e) {
    out.writeln("zero chains: ", e.message());
  }
}
