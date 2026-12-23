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
  biology::metabolism::Network net;
  net.stoichiometry = mat({{1.0, -1.0, -1.0, 0.0, 0.0}, {0.0, 1.0, 0.0, 1.0, -1.0}, {0.0, 0.0, 1.0, -1.0, 0.0}});
  net.lower = vec({0.0, 0.0, 0.0, 0.0, 0.0});
  net.upper = vec({10.0, 6.0, 100.0, 8.0, 100.0});
  const auto biomass = vec({0.0, 0.0, 0.0, 0.0, 1.0});
  // flux variability allowing the cell to run below its optimum: at 100%, 90% and 50% of the best biomass
  for (double fraction : {1.0, 0.9, 0.5}) {
    const auto range = metabolism::flux_variability(net, biomass, fraction);
    out.writeln("at ", fraction * 100.0, "% of the optimum: lowest = ", flat(range.minimum), ", highest = ", flat(range.maximum));
  }
}
