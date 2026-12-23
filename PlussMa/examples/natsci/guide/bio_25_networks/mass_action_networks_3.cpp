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
  const auto k = vec({10.0, 5.0, 5.0, 2.0, 1.0});
  // the approach to the steady state, from an empty cell
  const auto rate = [&](const pluss::Series &x) { return reaction::rate(network, x, k); };
  for (double t : {0.5, 2.0, 8.0, 30.0}) out.writeln("time ", t, ": (E, S, C, P) = ", flat(dynamics::simulate(rate, vec({1.0, 0.0, 0.0, 0.0}), 0.0, t, 4000)));
  // the Jacobian of the rates at the steady state decides stability: all its eigenvalues must have negative real part
  const auto steady = reaction::steady_state(network, k, vec({1.0, 1.0, 0.1, 1.0}), mat({{1.0, 0.0, 1.0, 0.0}}), vec({1.0}));
  out.writeln("Jacobian at the steady state (4 x 4) = ", flat(reaction::jacobian(network, steady.state, k)));
}
