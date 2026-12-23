// Sampled starts. A grid grows fast with the number of parameters; `sample_starts` spreads any number of starts evenly over a box
// instead (a Latin hypercube: each parameter's range is cut into as many slices as there are starts and every slice is used once).
// The same seed gives the same starts. The count of distinct solutions found rises with the number of starts until every minimum is hit.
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
  const Pack lower({{"x", pluss::make_series(-5.0).to(pluss::ScalarType::Float64).reshape({1})}, {"y", pluss::make_series(-5.0).to(pluss::ScalarType::Float64).reshape({1})}});
  const Pack upper({{"x", pluss::make_series(5.0).to(pluss::ScalarType::Float64).reshape({1})}, {"y", pluss::make_series(5.0).to(pluss::ScalarType::Float64).reshape({1})}});

  for (const std::int64_t count : {2, 4, 8, 16, 32}) {
    const auto found = optim::scan([&](const Pack &x0) { return optim::optima(problem, x0, options); }, optim::sample_starts(lower, upper, count, 2024));
    out.writeln("starts =", count, " distinct solutions =", found.solutions().size());
  }
}
