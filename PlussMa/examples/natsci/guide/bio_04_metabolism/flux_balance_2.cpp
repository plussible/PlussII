#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace metabolism = biology::metabolism;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // metabolites A, B, C; reactions 0 uptake -> A, 1 A -> B, 2 A -> C, 3 C -> B, 4 B -> biomass
  biology::metabolism::Network net;
  net.stoichiometry = mat({{1.0, -1.0, -1.0, 0.0, 0.0}, {0.0, 1.0, 0.0, 1.0, -1.0}, {0.0, 0.0, 1.0, -1.0, 0.0}});
  net.lower = vec({0.0, 0.0, 0.0, 0.0, 0.0});
  net.upper = vec({10.0, 6.0, 100.0, 8.0, 100.0});
  const auto biomass = vec({0.0, 0.0, 0.0, 0.0, 1.0});
  // how does the best biomass depend on the uptake? the sweep replaces the bounds of reaction 0 by each value in one batched solve
  const auto uptake = vec({0.0, 4.0, 8.0, 12.0, 14.0, 16.0, 20.0});
  const auto sweep = metabolism::sweep_flux(net, biomass, 0, uptake);
  out.writeln("uptake limit      ", flat(uptake));
  out.writeln("best biomass      ", flat(sweep.objective));
  out.writeln("solver status     ", flat(sweep.status.to(pluss::ScalarType::Float64)), "   (0 = optimal, anything else = no solution)");
}
