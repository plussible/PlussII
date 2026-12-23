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
  // the dual of the problem: how much would one more unit of each metabolite be worth?
  const auto best = metabolism::flux_balance(net, biomass);
  out.writeln("best biomass                    = ", flat(best.objective));
  out.writeln("shadow prices of A, B, C        = ", flat(best.shadow_price));
  // loosening the direct step A -> B from 6 to 7 raises the optimum only if that step is the bottleneck
  auto looser = net;
  looser.upper = vec({10.0, 7.0, 100.0, 8.0, 100.0});
  out.writeln("best biomass with A -> B up to 7 = ", flat(metabolism::flux_balance(looser, biomass).objective));
  auto more = net;
  more.upper = vec({12.0, 6.0, 100.0, 8.0, 100.0});
  out.writeln("best biomass with uptake up to 12 = ", flat(metabolism::flux_balance(more, biomass).objective));
}
