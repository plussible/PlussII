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
  // the enzyme is conserved: E + C = 1. The steady state solves rate(x) = 0 together with that law
  const auto conservation = mat({{1.0, 0.0, 1.0, 0.0}});
  const auto totals = vec({1.0});
  const auto steady = reaction::steady_state(network, k, vec({1.0, 1.0, 0.1, 1.0}), conservation, totals);
  out.writeln("steady state (E, S, C, P) = ", flat(steady.state));
  out.writeln("converged = ", steady.converged ? "yes" : "no", " after ", steady.iterations, " iterations, largest rate ", flat(steady.residual)[0]);
  const auto s = flat(steady.state);
  out.writeln("flux through the enzyme (kcat C) = ", 5.0 * s[2], ", product removal (k5 P) = ", 1.0 * s[3], ", substrate supply = 2");
  // several parameter sets at once: three supply rates, three steady states from one call (the enzyme can pass at most kcat * 1 = 5 per unit time)
  const auto supply = vec({0.5, 2.0, 4.0});
  const auto ks = vec({10.0, 5.0, 5.0, 0.5, 1.0, 10.0, 5.0, 5.0, 2.0, 1.0, 10.0, 5.0, 5.0, 4.0, 1.0}).reshape({3, 5});
  const auto starts = vec({1.0, 1.0, 0.1, 1.0, 1.0, 1.0, 0.1, 1.0, 1.0, 1.0, 0.1, 1.0}).reshape({3, 4});
  out.writeln("substrate supply                       ", flat(supply));
  out.writeln("steady substrate level, three supplies ", flat(reaction::steady_state(network, ks, starts, conservation, totals).state.select(-1, 1)));
}
