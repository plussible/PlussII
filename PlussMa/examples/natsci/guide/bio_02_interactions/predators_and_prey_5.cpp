#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace inter = biology::population::interaction;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // the invariant measures the integration: a coarse step drifts off the exact orbit
  const double alpha = 1.0, beta = 0.5, gamma = 0.75, delta = 0.25;
  const auto start = vec({4.0, 1.0});
  const auto rate = [&](const pluss::Series &s) { return inter::predator_prey_rate(s, alpha, beta, gamma, delta); };
  out.writeln("invariant at t = 0 = ", flat(inter::predator_prey_invariant(start, alpha, beta, gamma, delta)));
  for (int steps : {20, 100, 4000}) {
    const auto s = dynamics::simulate(rate, start, 0.0, 20.0, steps);
    out.writeln(steps, " steps: invariant at t = 20 = ", flat(inter::predator_prey_invariant(s, alpha, beta, gamma, delta)));
  }
}
