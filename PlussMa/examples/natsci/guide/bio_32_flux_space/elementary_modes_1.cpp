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
  const auto net = bypass();
  // elementary modes: the minimal pathways of the network, each a flux vector scaled to a largest entry of 1
  const auto modes = metabolism::elementary_modes(net);
  out.writeln("number of modes ", std::vector<double>{static_cast<double>(modes.size(0))});
  for (std::int64_t i = 0; i < modes.size(0); ++i)
    out.writeln("mode ", std::vector<double>{static_cast<double>(i + 1)}, " (uptake, A->B, A->C, C->B, biomass) ", flat(modes.select(0, i)));
  // each mode satisfies the steady state S v = 0
  out.writeln("largest |S v| over the modes ", std::vector<double>{net.stoichiometry.matmul(modes.transpose(0, 1)).abs().max().item<double>()});
}
