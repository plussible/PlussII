#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace community = biology::population::community;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

// the trait x is, say, beak size. Resources are richest at x = 0: carrying capacity K(x) = exp(-x^2 / 2 sk^2).
// Competition is strongest between similar individuals: alpha(y, x) = exp(-(y - x)^2 / 2 sa^2). The invasion fitness of a mutant y in a resident x is 1 - alpha K(x) / K(y).
static community::Fitness landscape(double sk, double sa) {
  return [=](const pluss::Series &mutant, const pluss::Series &resident) {
    const auto carrying = [=](const pluss::Series &x) { return x.square().mul(-0.5 / (sk * sk)).exp(); };
    const auto kernel = [=](const pluss::Series &y, const pluss::Series &x) { return y.sub(x).square().mul(-0.5 / (sa * sa)).exp(); };
    return community::logistic_competition_fitness(mutant, resident, carrying, kernel);
  };
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  // the direction of selection: the selection gradient is the slope of the invasion fitness at a resident. Residents on both sides of the optimum x = 0, with sk = 1 and sa = 1.5
  const auto fitness = landscape(1.0, 1.5);
  const auto x = vec({-1.5, -0.5, 0.0, 0.5, 1.5});
  out.writeln("resident trait x            ", flat(x));
  out.writeln("selection gradient          ", flat(community::selection_gradient(fitness, x)));
  // evolution moves the trait up the gradient until it vanishes: the singular strategy
  out.writeln("singular strategy from x = 1.0  ", flat(community::singular_strategy(fitness, vec({1.0}))));
  out.writeln("distance of the singular strategy from x = -2.0 to 0 = ", std::abs(flat(community::singular_strategy(fitness, vec({-2.0})))[0]));
}
