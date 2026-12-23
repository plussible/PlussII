#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace reaction = natsci::common::reaction;
namespace dynamics = natsci::common::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// species (E, S, C, P). Reactions: 1 E + S -> C, 2 C -> E + S, 3 C -> E + P, 4 -> S (supply), 5 P -> (removal)
static reaction::Network enzyme_network() {
  const auto stoichiometry = mat({{-1, -1, 1, 0}, {1, 1, -1, 0}, {1, 0, -1, 1}, {0, 1, 0, 0}, {0, 0, 0, -1}});
  const auto orders = mat({{1, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 1}});
  return reaction::make(stoichiometry, orders);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto network = enzyme_network();
  const auto k = vec({10.0, 5.0, 5.0, 2.0, 1.0});       // rate constants of the five reactions
  const auto x = vec({1.0, 0.5, 0.0, 0.0});             // enzyme 1, substrate 0.5, no complex, no product
  out.writeln("species = ", network.species(), ", reactions = ", network.reactions());
  out.writeln("reaction fluxes v = ", flat(reaction::flux(network, x, k)));
  out.writeln("rates of change dx/dt = ", flat(reaction::rate(network, x, k)));
  // many states at once: the same network, three different substrate levels in one call
  const auto states = mat({{1.0, 0.1, 0.0, 0.0}, {1.0, 0.5, 0.0, 0.0}, {1.0, 2.0, 0.0, 0.0}});
  out.writeln("dS/dt for substrate 0.1, 0.5, 2 = ", flat(reaction::rate(network, states, k).select(-1, 1)));
}
