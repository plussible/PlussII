#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace inter = population::interaction;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a batch of four ecosystems that differ in the predator death rate gamma, started at the same point: the equilibria and the invariants
  const auto gamma = vec({0.5, 0.75, 1.0, 1.5});
  const auto like = gamma;
  const auto eq = inter::predator_prey_equilibrium(1.0, 0.5, gamma, 0.25, like);
  out.writeln("predator death rate         ", flat(gamma));
  out.writeln("equilibrium (prey, predator)  ", flat(eq));
  const auto start = vec({4.0, 1.0, 4.0, 1.0, 4.0, 1.0, 4.0, 1.0}).reshape({4, 2});
  const auto rate = [&](const pluss::Series &s) { return inter::predator_prey_rate(s, 1.0, 0.5, gamma, 0.25); };
  const auto later = dynamics::simulate(rate, start, 0.0, 15.0, 3000);
  out.writeln("state at time 15            ", flat(later));
  out.writeln("invariant at time 0         ", flat(inter::predator_prey_invariant(start, 1.0, 0.5, gamma, 0.25)));
  out.writeln("invariant at time 15        ", flat(inter::predator_prey_invariant(later, 1.0, 0.5, gamma, 0.25)));
}
