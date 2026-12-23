#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace inter = biology::population::interaction;
namespace dynamics = biology::dynamics;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // prey grows at 1.0, is eaten at 0.5 per predator; predators die at 0.75 and gain 0.25 per prey eaten
  const double alpha = 1.0, beta = 0.5, gamma = 0.75, delta = 0.25;
  const auto start = vec({4.0, 1.0});
  const auto equilibrium = inter::predator_prey_equilibrium(alpha, beta, gamma, delta, start.select(-1, 0));
  out.writeln("equilibrium (prey, predators) = ", flat(equilibrium));
  out.writeln("rate at the equilibrium       = ", flat(inter::predator_prey_rate(equilibrium, alpha, beta, gamma, delta)));

  const auto rate = [&](const pluss::Series &s) { return inter::predator_prey_rate(s, alpha, beta, gamma, delta); };
  out.writeln("invariant at t = 0            = ", flat(inter::predator_prey_invariant(start, alpha, beta, gamma, delta)));
  for (double t : {5.0, 10.0, 20.0}) {
    const auto s = dynamics::simulate(rate, start, 0.0, t, 4000);
    out.writeln("t = ", t, ": state ", flat(s), ", invariant ", flat(inter::predator_prey_invariant(s, alpha, beta, gamma, delta)));
  }
}
