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
  const auto stoichiometry = mat({{-1, -1, 1, 0}, {1, 1, -1, 0}});
  // the stoichiometry and the order matrix must have the same shape: one row per reaction, one column per species
  try {
    (void)reaction::make(stoichiometry, mat({{1, 1, 0, 0}}));
  } catch (const pluss::Error &e) {
    out.writeln("orders with a missing row: ", e.message());
  }
  // a rate constant must be given for every reaction, and the steady-state search starts from a positive state
  try {
    (void)reaction::steady_state(enzyme_network(), vec({10.0, 5.0, 5.0, 2.0, 1.0}), vec({1.0, 0.0, 0.1, 1.0}), mat({{1.0, 0.0, 1.0, 0.0}}), vec({1.0}));
  } catch (const pluss::Error &e) {
    out.writeln("a zero concentration in the starting guess: ", e.message());
  }
  // a supply of 8 is more than the enzyme can ever process (at most kcat x total enzyme = 5): there is no steady state, and the solver says so
  const auto overloaded = reaction::steady_state(enzyme_network(), vec({10.0, 5.0, 5.0, 8.0, 1.0}), vec({1.0, 1.0, 0.1, 1.0}), mat({{1.0, 0.0, 1.0, 0.0}}), vec({1.0}), 1e-12, 200);
  out.writeln("supply 8, capacity 5: converged = ", overloaded.converged ? "yes" : "no");
}
