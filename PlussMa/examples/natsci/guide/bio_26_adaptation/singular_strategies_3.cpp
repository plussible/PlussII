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
  // the second derivatives that classify the singular strategy, as a function of the competition width
  const auto x_star = vec({0.0});
  out.writeln("sa      f_yy (curvature in the mutant)   f_xy (mixed)    f_xy + f_yy");
  for (double sa : {0.5, 1.0, 1.5}) {
    const auto d = community::second_derivatives(landscape(1.0, sa), x_star);
    out.writeln(sa, "   ", (d.fyy).reshape({-1}).select(0, 0).item<double>(), "   ", (d.fxy).reshape({-1}).select(0, 0).item<double>(), "   ", (d.fxy).reshape({-1}).select(0, 0).item<double>() + (d.fyy).reshape({-1}).select(0, 0).item<double>());
  }
}
