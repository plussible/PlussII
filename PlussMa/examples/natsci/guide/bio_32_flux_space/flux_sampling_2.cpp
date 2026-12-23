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
  // the same network at the biomass optimum: pin the biomass flux at its maximum and sample the alternatives. Uptake = 10 forces everything to balance
  auto fixed = net;
  fixed.lower = vec({10.0, 0.0, 0.0, 0.0, 10.0});
  const auto sample = metabolism::sample_fluxes(fixed, 4, 500, 10, 3);
  const auto flux = sample.fluxes.reshape({2000, 5});
  out.writeln("mean fluxes          ", flat(flux.mean(0)));
  out.writeln("smallest fluxes      ", flat(flux.amin(0, false)));
  out.writeln("largest fluxes       ", flat(flux.amax(0, false)));
  out.writeln("reactions held fixed ", std::vector<double>{static_cast<double>(sample.fixed_reactions.size())});
  // the flux through A->B can be anywhere between 2 and 6 (the range of flux variability at the optimum); its mean shows how the sampler spreads
  const auto fba = metabolism::flux_variability(fixed, vec({0.0, 0.0, 0.0, 0.0, 1.0}));
  out.writeln("variability range of A->B ", std::vector<double>{flat(fba.minimum)[1], flat(fba.maximum)[1]});
}
