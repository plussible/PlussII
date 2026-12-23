// A first scan. One run of a local solver ends at the minimum nearest its start, and this function has four. `scan` runs the solver
// from every point of a grid of starts and reports each distinct minimum with the number of runs that reached it.
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

// Himmelblau: four minima, all with objective 0.
optim::ConstrainedProblem himmelblau() {
  optim::ConstrainedProblem problem;
  problem.objective.autodiff = [](const Pack &p) {
    const auto x = p.at("x");
    const auto y = p.at("y");
    return (x * x + y - 11.0).square() + (x + y * y - 7.0).square();
  };
  return problem;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto problem = himmelblau();
  const optim::OptimaOptions options;
  const auto starts = optim::grid_starts({{"x", {-4.0, -1.0, 1.0, 4.0}}, {"y", {-4.0, -1.0, 1.0, 4.0}}});
  const auto found = optim::scan([&](const Pack &x0) { return optim::optima(problem, x0, options); }, starts);

  out.writeln("starts =", found.runs().size(), " converged =", found.converged(), " failed =", found.failed());
  out.writeln("distinct solutions =", found.solutions().size());
  for (const auto &s : found.solutions()) {
    out.writeln("  x =", s.point.at("x").items<double>(), " y =", s.point.at("y").items<double>(), " reached by", s.reached, "runs, first run", s.first);
  }
}
