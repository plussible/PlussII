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
  // the bypass network with the C -> B reaction given no upper bound
  auto net = bypass();
  net.upper = vec({10.0, 6.0, 100.0, std::numeric_limits<double>::infinity(), 100.0});
  const auto sample = metabolism::sample_fluxes(net, 4, 500, 10, 3);
  out.writeln("truncated bounds ", std::vector<double>{static_cast<double>(sample.truncated_bounds)});
  const auto flux = sample.fluxes.reshape({2000, 5});
  out.writeln("mean flux of C -> B        ", flat(flux.select(1, 3).mean()));
  out.writeln("largest sampled flux of C -> B ", std::vector<double>{flux.select(1, 3).amax(0, false).item<double>()});
  // with a bound of 8 the same reaction is limited by the network itself
  const auto bounded = metabolism::sample_fluxes(bypass(), 4, 500, 10, 3);
  out.writeln("with the bound 8: mean     ", flat(bounded.fluxes.reshape({2000, 5}).select(1, 3).mean()));
}
