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
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto x_star = vec({0.0});
  // is the singular strategy where evolution stops, or where the population splits in two? Competition broader than the resource (sa > sk) leaves it stable; narrower competition makes it unstable
  for (double sa : {0.5, 0.8, 1.0, 1.2, 2.0}) {
    const auto fitness = landscape(1.0, sa);
    const auto c = community::classify(fitness, x_star);
    const auto yes = [](const pluss::Series &b) { return flat(b.to(pluss::ScalarType::Float64))[0] > 0.5 ? "yes" : "no"; };
    out.writeln("competition width ", sa, ": convergence stable ", yes(c.convergence_stable), ", evolutionarily stable ", yes(c.evolutionarily_stable), ", branching point ", yes(c.branching), ", end point of evolution ", yes(c.css));
  }
}
