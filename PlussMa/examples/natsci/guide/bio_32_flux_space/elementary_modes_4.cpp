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
  const auto modes = metabolism::elementary_modes(net);
  // a flux built from the two modes with weights 4 and 6: it is a steady state and inside the bounds
  const auto v = modes.select(0, 0).mul(4.0).add(modes.select(0, 1).mul(6.0));
  out.writeln("4 x mode 1 + 6 x mode 2 ", flat(v));
  out.writeln("steady state (S v)      ", flat(net.stoichiometry.matmul(v.unsqueeze(-1))));
  out.writeln("within the bounds       ", std::vector<double>{v.le(net.upper).all().item<bool>() && v.ge(net.lower).all().item<bool>() ? 1.0 : 0.0});
  // weights 7 and 3: a steady state, but the direct route A -> B would carry 7, above its bound of 6
  const auto w = modes.select(0, 0).mul(7.0).add(modes.select(0, 1).mul(3.0));
  out.writeln("7 x mode 1 + 3 x mode 2 ", flat(w));
  out.writeln("steady state (S v)      ", flat(net.stoichiometry.matmul(w.unsqueeze(-1))));
  out.writeln("within the bounds       ", std::vector<double>{w.le(net.upper).all().item<bool>() && w.ge(net.lower).all().item<bool>() ? 1.0 : 0.0});
}
