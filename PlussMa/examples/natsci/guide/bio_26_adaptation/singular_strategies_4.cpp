#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace community = biology::population::community;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }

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
  // evolution by small steps along the gradient (a simple adaptive walk) started from x = 1.5, for sa = 1.5 (a true end point) and sa = 0.5 (a branching point): both walks look the same
  for (double sa : {1.5, 0.5}) {
    const auto fitness = landscape(1.0, sa);
    auto x = vec({1.5});
    std::vector<pluss::Series> path;   // the distance at the steps asked for
    for (int step = 1; step <= 60; ++step) {
      x = x.add(community::selection_gradient(fitness, x).mul(0.5));
      if (step == 10 || step == 30 || step == 60) path.push_back(x.reshape({-1}).slice(0, 0, 1, 1).abs());
    }
    out.writeln("competition width ", sa, ": distance of the trait from x = 0 after 10, 30, 60 steps = ", path.front().unite(std::vector<pluss::Series>(path.begin() + 1, path.end()), 0));
  }
}
