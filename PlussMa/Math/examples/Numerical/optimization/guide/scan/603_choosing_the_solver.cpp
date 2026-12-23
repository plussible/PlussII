// The solver is a function you write, so a scan can compare algorithms on the same starts: how many runs converge, how many distinct
// minima come out, and what it cost in iterations and objective evaluations.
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
  const auto starts = optim::grid_starts({{"x", {-4.0, -1.0, 1.0, 4.0}}, {"y", {-4.0, -1.0, 1.0, 4.0}}});
  const std::vector<std::pair<std::string, optim::OptimaAlgorithm>> algorithms = {
      {"SequentialQP", optim::OptimaAlgorithm::SequentialQP},
      {"InternalProtocol", optim::OptimaAlgorithm::InternalProtocol},
      {"WorkingSet", optim::OptimaAlgorithm::WorkingSet},
      {"MeritMethod", optim::OptimaAlgorithm::MeritMethod}};
  for (const auto &[name, algorithm] : algorithms) {
    optim::OptimaOptions options;
    options.algorithm = algorithm;
    const auto found = optim::scan([&](const Pack &x0) { return optim::optima(problem, x0, options); }, starts);
    std::int64_t iterations = 0, evaluations = 0;
    for (const auto &run : found.runs()) {
      iterations += run.outcome.iterations;
      evaluations += run.outcome.evaluations;
    }
    out.writeln(name, ": converged", found.converged(), "of", found.runs().size(), " solutions", found.solutions().size(), " iterations", iterations, " evaluations", evaluations);
  }
}
