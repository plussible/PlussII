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
// metabolites A, B, C; reactions: 0 uptake -> A, 1 A -> B, 2 B -> C, 3 C -> A, 4 B -> biomass. Reactions 1, 2, 3 form a cycle A -> B -> C -> A
static metabolism::Network looped() {
  metabolism::Network net;
  net.stoichiometry = mat({{1.0, -1.0, 0.0, 1.0, 0.0}, {0.0, 1.0, -1.0, 0.0, -1.0}, {0.0, 0.0, 1.0, -1.0, 0.0}});
  net.lower = vec({0.0, 0.0, 0.0, 0.0, 0.0});
  net.upper = vec({10.0, 1000.0, 1000.0, 1000.0, 1000.0});
  return net;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto net = looped();
  const auto biomass = vec({0.0, 0.0, 0.0, 0.0, 1.0});
  // a flux vector with a loop: 10 units go from uptake to biomass, and 7 units circulate through A -> B -> C -> A
  const auto looping = vec({10.0, 17.0, 7.0, 7.0, 10.0});
  out.writeln("steady state S v (should be 0) ", flat(net.stoichiometry.matmul(looping.unsqueeze(-1))));
  const auto clean = metabolism::loopless_solution(net, biomass, looping);
  out.writeln("flux vector with a loop     ", flat(looping));
  out.writeln("after removing the loop     ", flat(clean));
  // a batch: three flux vectors cleaned in one call
  const auto many = pluss::series::make({{10.0, 17.0, 7.0, 7.0, 10.0}, {10.0, 12.0, 2.0, 2.0, 10.0}, {10.0, 10.0, 0.0, 0.0, 10.0}}).to(pluss::ScalarType::Float64);
  const auto cleaned = metabolism::loopless_solution(net, biomass, many);
  out.writeln("three vectors, cycle flux before ", flat(many.select(1, 2)));
  out.writeln("three vectors, cycle flux after  ", flat(cleaned.select(1, 2)));
}
