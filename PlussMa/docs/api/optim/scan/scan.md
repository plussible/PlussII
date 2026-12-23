<!-- generated from scan.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 000000000000 -->

# `optim::scan`

Runs a solver from every starting point in parallel and reports the best fit, every distinct local solution and what each start did.

## Signature

```cpp
template <typename Solve>
optim::ScanResult optim::scan(Solve &&solve, const std::vector<optim::ScanStart> &starts, const optim::ScanOptions &options = {});
```

## What It Does

A single run of a local optimizer ends at the minimum nearest its starting point. When the objective has several minima, or when the start is a guess, one run says little about what else is there. `scan` runs the solver from every point of a set of starts and gathers what came back: the best solution, every distinct local solution that was reached with the number of runs that reached it, and the record of each run.

The solver is any callable that takes a starting point (an `optim::ScanStart`, which is an `optim::ParameterPack<pluss::Series>`) and returns what it found, either an `optim::ScanOutcome` or the `optim::OptimaState` that `optima` returns. It may call `optima` with any algorithm and options, a derivative-free solver, or code of your own. The starts come from [`grid_starts`](grid_starts.md), [`sample_starts`](sample_starts.md) or a vector you build.

The runs are independent and execute in parallel on the worker threads. Each result is stored at the position of its start, so the order of `runs()` and the numbers in it do not depend on the number of threads. A start whose solver raises a `pluss::Error` is recorded as failed, with the message, and does not stop the others.

Two converged runs count as the same solution when their objectives and every parameter agree within `ScanOptions::merge_tolerance`; the solutions are listed lowest objective first.

## Parameters

`solve`
: The callable run from each start. It takes a `const optim::ScanStart &` and returns `optim::ScanOutcome` or `optim::OptimaState`. It must be safe to call from several threads at once: capture the problem and the options by reference or value and do not write to shared state.

`starts`
: The starting points, one run each. At least one is required. Build them with `grid_starts`, `sample_starts` or by hand; every start has the names and shapes the solver expects.

`options`
: How the runs are merged and executed; see [`ScanOptions`](ScanOptions.md). The default merges at `1e-4`, runs in parallel on all threads and counts only converged runs as solutions.

## Returns

An `optim::ScanResult` holding every run, the distinct solutions (lowest objective first) and the counts of converged and failed runs. Read it through its [methods](ScanResult.md).

## Errors

- `optim::scan: give at least one starting point`: `starts` is empty.
- `optim::scan: merge_tolerance must not be negative`.
- An error raised by the solver for one start is not raised here; it is recorded in that run (`failed`) with its message.

## Practical Examples

Examples 1 and 2 run a scan over a function with four minima; the others show the options, a failing start and the error.

### Example 1

A grid of sixteen starting points over a function with four equal minima. The scan finds all four and counts how many runs ended at each. The four objectives are zero to rounding, so the order in which the solutions are listed follows those tiny differences.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

// Four minima, all with objective 0.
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
  optim::OptimaOptions options;
  const auto found = optim::scan([&](const Pack &x0) { return optim::optima(problem, x0, options); },
      optim::grid_starts({{"x", {-4.0, -1.0, 1.0, 4.0}}, {"y", {-4.0, -1.0, 1.0, 4.0}}}));
  out.writeln("starts =", found.runs().size(), " converged =", found.converged(), " distinct solutions =", found.solutions().size());
  for (const auto &s : found.solutions()) {
    out.writeln("x =", s.point.at("x").items<double>(), " y =", s.point.at("y").items<double>(), " objective =", s.value, " reached by", s.reached, "runs");
  }
  out.writeln("best objective =", found.best().value);
}
```

Output

```text
starts = 16  converged = 16  distinct solutions = 4
x = [3.5844]  y = [-1.8481]  objective = 0.0000  reached by 3 runs
x = [-2.8051]  y = [3.1313]  objective = 0.0000  reached by 4 runs
x = [-3.7793]  y = [-3.2832]  objective = 0.0000  reached by 4 runs
x = [3.0000]  y = [2.0000]  objective = 0.0000  reached by 5 runs
best objective = 0.0000
```

### Example 2

Any algorithm can be the solver: the same scan with `InternalProtocol` instead of the default `optima` algorithm.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

// Four minima, all with objective 0.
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
  optim::OptimaOptions options;
  options.algorithm = optim::OptimaAlgorithm::InternalProtocol;
  const auto found = optim::scan([&](const Pack &x0) { return optim::optima(problem, x0, options); }, optim::grid_starts({{"x", {-4.0, -1.0, 1.0, 4.0}}, {"y", {-4.0, -1.0, 1.0, 4.0}}}));
  out.writeln("converged =", found.converged(), " distinct solutions =", found.solutions().size());
  for (const auto &s : found.solutions()) {
    out.writeln("x =", s.point.at("x").items<double>(), " y =", s.point.at("y").items<double>(), " objective =", s.value, " reached by", s.reached, "runs");
  }
}
```

Output

```text
converged = 16  distinct solutions = 4
x = [-3.7793]  y = [-3.2832]  objective = 0.0000  reached by 5 runs
x = [3.0000]  y = [2.0000]  objective = 0.0000  reached by 4 runs
x = [-2.8051]  y = [3.1313]  objective = 0.0000  reached by 4 runs
x = [3.5844]  y = [-1.8481]  objective = 0.0000  reached by 3 runs
```

### Example 3

Running in order gives the same runs as running in parallel: each result is stored at its start, so only the speed differs.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

// Four minima, all with objective 0.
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
  optim::OptimaOptions options;
  const auto starts = optim::grid_starts({{"x", {-4.0, -1.0, 1.0, 4.0}}, {"y", {-4.0, -1.0, 1.0, 4.0}}});
  auto solve = [&](const Pack &x0) { return optim::optima(problem, x0, options); };
  optim::ScanOptions in_order;
  in_order.parallel = false;
  const auto a = optim::scan(solve, starts);
  const auto b = optim::scan(solve, starts, in_order);
  bool same = a.runs().size() == b.runs().size();
  for (std::size_t i = 0; i < a.runs().size(); ++i) same = same && a.runs()[i].outcome.value == b.runs()[i].outcome.value && a.runs()[i].outcome.iterations == b.runs()[i].outcome.iterations;
  out.writeln("identical runs =", same ? "yes" : "no");
}
```

Output

```text
identical runs = yes
```

### Example 4

A solver that raises an error for some starts: those runs are recorded as failed with the message, and the others are unaffected.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto starts = optim::grid_starts({{"x", {-1.0, 1.0, 2.0}}});
  const auto found = optim::scan(
      [](const Pack &x0) -> optim::ScanOutcome {
        const double x = x0.at("x").items<double>()[0];
        if (x < 0.0) pluss::throw_error("the model is not defined for x < 0");
        optim::ScanOutcome result;
        result.point = x0;
        result.value = (x - 1.5) * (x - 1.5);
        result.converged = true;
        return result;
      },
      starts);
  out.writeln("failed =", found.failed(), " converged =", found.converged());
  out.writeln("message of run 0 :", found.runs()[0].outcome.message);
  out.writeln("best objective =", found.best().value);
}
```

Output

```text
failed = 1  converged = 2
message of run 0 : the model is not defined for x < 0
best objective = 0.2500
```

### Example 5

Errors: a scan needs at least one starting point.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  try {
    const auto found = optim::scan([](const Pack &x0) { return optim::ScanOutcome{x0}; }, std::vector<optim::ScanStart>{});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
optim::scan: give at least one starting point
```

## See Also

- [`grid_starts`](grid_starts.md): the starts of a grid.
- [`sample_starts`](sample_starts.md): starts spread over a box.
- [`outcome`](outcome.md): the outcome of an `optima` run.
- [`ScanOptions`](ScanOptions.md): merging and execution.
- [`ScanResult`](ScanResult.md): reading the result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sample_starts.html">
    <span class="label">Previous</span>
    <span class="title">sample_starts</span>
  </a>
</div>
<!-- apiref:nav:end -->
