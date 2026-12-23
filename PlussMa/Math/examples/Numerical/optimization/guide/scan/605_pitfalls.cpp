// Three things a scan reports that are easy to read past: a merge tolerance that fuses distinct minima, a solver that gives up
// on some starts, and runs that stop without converging.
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
  auto solve = [&](const Pack &x0) { return optim::optima(problem, x0, options); };

  // 1. A merge tolerance that is too large fuses minima that are really different.
  optim::ScanOptions coarse;
  coarse.merge_tolerance = 10.0;
  out.writeln("merge_tolerance 1e-4 :", optim::scan(solve, starts).solutions().size(), "solutions;  merge_tolerance 10 :", optim::scan(solve, starts, coarse).solutions().size(), "solution");

  // 2. A solver that raises an error on part of the grid: those runs are marked failed, the scan goes on.
  const auto guarded = optim::scan(
      [&](const Pack &x0) {
        if (x0.at("x").items<double>()[0] < 0.0) pluss::throw_error("the model is not defined for x < 0");
        return optim::optima(problem, x0, options);
      },
      starts);
  out.writeln("guarded solver : failed", guarded.failed(), " converged", guarded.converged(), " solutions", guarded.solutions().size());

  // 3. Runs that stop at the iteration limit are not solutions unless you ask for them.
  optim::OptimaOptions short_runs;
  short_runs.sequential_qp.max_iterations = 2;
  auto stopped = [&](const Pack &x0) { return optim::optima(problem, x0, short_runs); };
  optim::ScanOptions keep;
  keep.keep_unconverged = true;
  out.writeln("two iterations : converged", optim::scan(stopped, starts).converged(), " solutions", optim::scan(stopped, starts).solutions().size(),
              " with keep_unconverged", optim::scan(stopped, starts, keep).solutions().size());
}
