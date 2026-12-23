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
  // sample the flux space: 4 chains of 500 samples each, 10 steps apart, from a fixed seed
  const auto sample = metabolism::sample_fluxes(net, 4, 500, 10, 3);
  out.writeln("shape [chains, samples, reactions] ", std::vector<double>{static_cast<double>(sample.fluxes.size(0)), static_cast<double>(sample.fluxes.size(1)), static_cast<double>(sample.fluxes.size(2))});
  out.writeln("Chebyshev centre (the start) ", flat(sample.chebyshev_centre));
  out.writeln("Chebyshev radius              ", std::vector<double>{sample.chebyshev_radius});
  out.writeln("reactions held at one value   ", std::vector<double>{static_cast<double>(sample.fixed_reactions.size())});
  out.writeln("bounds that were truncated    ", std::vector<double>{static_cast<double>(sample.truncated_bounds)});
  const auto flux = sample.fluxes.reshape({2000, 5});
  out.writeln("mean flux of each reaction    ", flat(flux.mean(0)));
  out.writeln("smallest sampled flux         ", flat(flux.amin(0, false)));
  out.writeln("largest sampled flux          ", flat(flux.amax(0, false)));
  out.writeln("largest |S v| over all samples ", std::vector<double>{net.stoichiometry.matmul(flux.transpose(0, 1)).abs().max().item<double>()});
}
