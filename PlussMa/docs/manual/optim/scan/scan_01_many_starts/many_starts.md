<!-- generated from many_starts.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# Many starting points

[Back to Scanning from Many Starting Points](../scan_01_many_starts.md)

The task: find every local minimum of an objective that a solver can reach, and tell which is the best, without choosing the starting point by hand.

## How it works

`scan` takes a solver, a list of starting points and options. It calls the solver once per start, on the worker threads, and stores each answer at the position of its start, so the result does not depend on how many threads ran. Each run is a record: where it started and a `ScanOutcome` (final point, objective, convergence flag, counts, message). Converged runs that ended at the same place, within `merge_tolerance`, are one solution; the solutions are listed lowest objective first and each carries how many runs reached it. A solver that raises a `pluss::Error` on some start is recorded as failed and the scan goes on.

The five programs below go from a first scan to a model fit and end with the ways a scan can mislead.

## Program 1: A first scan

```cpp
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
```

Output

```text
starts = 16  converged = 16  failed = 0
distinct solutions = 4
  x = [3.5844]  y = [-1.8481]  reached by 3 runs, first run 13
  x = [-2.8051]  y = [3.1313]  reached by 4 runs, first run 6
  x = [-3.7793]  y = [-3.2832]  reached by 4 runs, first run 5
  x = [3.0000]  y = [2.0000]  reached by 5 runs, first run 14
```
The function has four minima, all with objective zero. Sixteen starts on a 4 by 4 grid converge, and the scan lists the four distinct minima with how many starts ended at each: three, four, four and five, which add up to sixteen. The wide basins are the ones many starts fall into. `first` is the index of the first run that reached the solution, so `runs()[first].start` is a start that leads there.

## Program 2: Sampled starts

```cpp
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
```

Output

```text
starts = 2  distinct solutions = 2
starts = 4  distinct solutions = 3
starts = 8  distinct solutions = 4
starts = 16  distinct solutions = 4
starts = 32  distinct solutions = 4
```
A grid needs as many starts as the product of the value counts, which grows quickly with the number of parameters. `sample_starts` takes any count over a box and spreads them evenly, so each parameter's range is covered however few starts there are. The table reads as coverage: two starts found two minima, four found three, and from eight starts on all four are found. With a fixed seed the numbers are the same on every run. A count that finds nothing new when it is doubled is a reasonable place to stop.

## Program 3: Choosing the solver

```cpp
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
```

Output

```text
SequentialQP : converged 16 of 16  solutions 4  iterations 147  evaluations 195
InternalProtocol : converged 16 of 16  solutions 4  iterations 148  evaluations 273
WorkingSet : converged 16 of 16  solutions 4  iterations 153  evaluations 254
MeritMethod : converged 16 of 16  solutions 4  iterations 239  evaluations 209
```
The solver is a function you write, so the same starts can drive each algorithm. All four converge from every start and find the same four minima; they differ in the work. `SequentialQP` takes the fewest iterations and evaluations here, `MeritMethod` the most iterations. A scan is a direct way to compare algorithms on a problem of your own before committing to one.

## Program 4: Fitting a model

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto f64 = pluss::ScalarType::Float64;
  // 120 observations: a cluster near -2 and a cluster near 2, spread by a fixed wave.
  const pluss::Series index = pluss::series::arange(0.0, 120.0, 1.0, f64);
  const pluss::Series sign = (index - 2.0 * (index / 2.0).floor()) * 4.0 - 2.0;   // alternates -2, 2
  const pluss::Series y = sign + (index * 1.7).sin() * 0.6;

  optim::ConstrainedProblem problem;
  problem.objective.autodiff = [&](const Pack &p) {
    const auto s = p.at("log_width").exp();
    const auto d1 = ((y - p.at("mean_a")) / s).square() * -0.5;
    const auto d2 = ((y - p.at("mean_b")) / s).square() * -0.5;
    // log of the mixture density, written with the larger exponent factored out
    const auto m = d1.maximum(d2);
    const auto log_mix = m + ((d1 - m).exp() + (d2 - m).exp()).log() - std::log(2.0);
    return -(log_mix - s.log()).sum();
  };
  const optim::OptimaOptions options;
  const auto starts = optim::grid_starts({{"mean_a", {-3.0, 0.0, 3.0}}, {"mean_b", {-3.0, 0.0, 3.0}}, {"log_width", {0.0}}});
  const auto found = optim::scan([&](const Pack &x0) { return optim::optima(problem, x0, options); }, starts);

  out.writeln("starts =", found.runs().size(), " converged =", found.converged());
  for (const auto &s : found.solutions()) {
    out.writeln("negative log-likelihood =", s.value, " means =", s.point.at("mean_a").items<double>(), s.point.at("mean_b").items<double>(),
                " width =", s.point.at("log_width").exp().items<double>(), " reached by", s.reached, "runs");
  }
}
```

Output

```text
starts = 9  converged = 9
negative log-likelihood = 40.2390  means = [-2.0023] [2.0100]  width = [0.4241]  reached by 3 runs
negative log-likelihood = 40.2390  means = [2.0100] [-2.0023]  width = [0.4241]  reached by 3 runs
negative log-likelihood = 146.1684  means = [0.0038] [0.0038]  width = [2.0505]  reached by 3 runs
```
Two equally weighted bell curves with a common width are fitted to 120 observations by maximum likelihood. The nine starts end at three solutions. Two have the best likelihood and are the same fit with the two means swapped: the model does not distinguish "first" from "second", so every good fit has a mirror image and each is reached by three starts. The third is the point where both means coincide, found by the starts that began with equal means; the objective there is much higher, so it is a stationary point and not a fit. Only the lowest objective is the answer, and `best()` returns it.

## Decisions

- **Grid or sample.** Use a grid when each parameter has a few meaningful values to try. Use `sample_starts` when there are many parameters, when parameters are vectors, or when you only know ranges.
- **How many starts.** Raise the count until the number of distinct solutions stops growing, as in Program 2.
- **Which solver.** Any: the scan does not depend on it. Compare algorithms on your starts as in Program 3.
- **Parallel or in order.** Leave `parallel` on. Turn it off to debug a solver, or set `workers` to leave cores for other work; the answer is the same.

## Pitfalls

```cpp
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
```

Output

```text
merge_tolerance 1e-4 : 4 solutions;  merge_tolerance 10 : 1 solution
guarded solver : failed 8  converged 8  solutions 2
two iterations : converged 0  solutions 0  with keep_unconverged 16
```
1. **A merge tolerance that is too large fuses real minima.** At `1e-4` the four minima are four solutions; at `10` they collapse into one. Two solutions are the same only when the objectives and every parameter agree within the tolerance, so a tolerance larger than the spacing of your minima hides them.
2. **A failing start is not an empty one.** The guarded solver raises an error for the starts with a negative first parameter: eight runs are failed, eight converge, and two solutions remain. Read `failed()` next to `converged()`; a low count of solutions may mean many failed starts and not few minima.
3. **Unconverged runs are not solutions.** With two iterations allowed, no run converges and `solutions()` is empty, so `best()` would raise an error. Setting `keep_unconverged` lists the sixteen points where the runs stopped, which shows where they got to, not where the minima are.

## Where next

- [`scan`](../../../../api/optim/scan/scan.md), [`ScanOptions`](../../../../api/optim/scan/ScanOptions.md): the call and its options.
- [`grid_starts`](../../../../api/optim/scan/grid_starts.md), [`sample_starts`](../../../../api/optim/scan/sample_starts.md): the starts.
- [`ScanResult`](../../../../api/optim/scan/ScanResult.md), [`ScanSolution`](../../../../api/optim/scan/ScanSolution.md), [`ScanRun`](../../../../api/optim/scan/ScanRun.md), [`ScanOutcome`](../../../../api/optim/scan/ScanOutcome.md): reading the result.
- [`outcome`](../../../../api/optim/scan/outcome.md): the record of an `optima` run.
- [Constrained optimization (Optima)](../../optima.md): the solver used here.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
</div>
<!-- apiref:nav:end -->
