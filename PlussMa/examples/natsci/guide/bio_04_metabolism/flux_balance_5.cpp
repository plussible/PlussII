#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace metabolism = biology::metabolism;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a reaction written backwards: uptake that removes A instead of adding it leaves nothing for growth
  for (double sign : {1.0, -1.0}) {
    metabolism::Network net;
    net.stoichiometry = mat({{sign, -1.0, -1.0, 0.0, 0.0}, {0.0, 1.0, 0.0, 1.0, -1.0}, {0.0, 0.0, 1.0, -1.0, 0.0}});
    net.lower = vec({0.0, 0.0, 0.0, 0.0, 0.0});
    net.upper = vec({10.0, 6.0, 100.0, 8.0, 100.0});
    const auto best = metabolism::flux_balance(net, vec({0.0, 0.0, 0.0, 0.0, 1.0}));
    out.writeln("uptake coefficient ", sign, ": biomass ", flat(best.objective), ", fluxes ", flat(best.flux));
  }
}
