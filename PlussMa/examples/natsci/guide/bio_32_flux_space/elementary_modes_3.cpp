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
  const auto first = metabolism::elementary_modes(bypass());
  out.writeln("first network: modes ", std::vector<double>{static_cast<double>(first.size(0))});
  for (std::int64_t i = 0; i < first.size(0); ++i)
    out.writeln("   mode ", std::vector<double>{static_cast<double>(i + 1)}, " uses ", std::vector<double>{first.select(0, i).ne(0.0).to(pluss::ScalarType::Float64).sum().item<double>()}, " reactions");
  // add a third route A -> B through a second enzyme: one more mode, and every extra parallel route adds one
  metabolism::Network net = bypass();
  net.stoichiometry = mat({{1.0, -1.0, -1.0, 0.0, 0.0, -1.0}, {0.0, 1.0, 0.0, 1.0, -1.0, 1.0}, {0.0, 0.0, 1.0, -1.0, 0.0, 0.0}});
  net.lower = vec({0.0, 0.0, 0.0, 0.0, 0.0, 0.0});
  net.upper = vec({10.0, 6.0, 100.0, 8.0, 100.0, 6.0});
  const auto three = metabolism::elementary_modes(net);
  out.writeln("with a second A -> B enzyme: modes ", std::vector<double>{static_cast<double>(three.size(0))});
  for (std::int64_t i = 0; i < three.size(0); ++i)
    out.writeln("   mode ", std::vector<double>{static_cast<double>(i + 1)}, " ", flat(three.select(0, i)));
}
