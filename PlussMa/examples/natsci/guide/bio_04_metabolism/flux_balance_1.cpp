#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace metabolism = biology::metabolism;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // metabolites A, B, C; reactions: 0 uptake -> A, 1 A -> B, 2 A -> C, 3 C -> B, 4 B -> biomass
  metabolism::Network net;
  net.stoichiometry = mat({{1.0, -1.0, -1.0, 0.0, 0.0},    // A
                           {0.0, 1.0, 0.0, 1.0, -1.0},     // B
                           {0.0, 0.0, 1.0, -1.0, 0.0}});   // C
  net.lower = vec({0.0, 0.0, 0.0, 0.0, 0.0});
  net.upper = vec({10.0, 6.0, 100.0, 8.0, 100.0});         // A -> B is limited to 6, C -> B to 8
  const auto biomass = vec({0.0, 0.0, 0.0, 0.0, 1.0});

  const auto best = metabolism::flux_balance(net, biomass);
  out.writeln("maximum biomass flux = ", best.objective);
  out.writeln("fluxes (uptake, A->B, A->C, C->B, biomass) = ", best.flux);

  const auto range = metabolism::flux_variability(net, biomass);
  out.writeln("lowest flux of each reaction at the optimum  = ", range.minimum);
  out.writeln("highest flux of each reaction at the optimum = ", range.maximum);

  const auto ko = metabolism::single_knockouts(net, biomass);
  out.writeln("biomass as each reaction is knocked out      = ", ko.objective);
  out.writeln("fraction of the wild-type biomass            = ", ko.ratio);
}
