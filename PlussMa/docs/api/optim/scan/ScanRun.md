<!-- generated from ScanRun.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `optim::ScanRun`

One run of a scan: the starting point, its outcome, and whether the solver raised an error.

`ScanResult::runs()` returns one `ScanRun` per starting point, in the order of the starts.

## Fields

| field | type | default | effect and when to change it |
|---|---|---|---|
| `start` | `optim::ScanStart` | `empty` | The starting point this run began from. |
| `outcome` | `optim::ScanOutcome` | `empty` | What the solver returned; for a failed run only `message` is set. |
| `failed` | `bool` | `false` | The solver raised a `pluss::Error`; `outcome.message` holds its text. |

### `start`

`optim::ScanStart`, default `empty`.

Use it to find which starts reached which solution.

### `outcome`

`optim::ScanOutcome`, default `empty`.

See [`ScanOutcome`](ScanOutcome.md).

### `failed`

`bool`, default `false`.

A failed run is never listed as a solution and does not stop the scan.

## Guidance

Read `failed` before `outcome`: the outcome of a failed run holds only the error message.

## Practical Examples

### Example 1

`start`: where the fourth run began.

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
  const auto found = optim::scan([&](const Pack &x0) { return optim::optima(problem, x0, options); }, optim::grid_starts({{"x", {-4.0, 3.5}}, {"y", {-4.0, -1.5}}}));
  const auto &run = found.runs()[3];
  out.writeln("start x =", run.start.at("x").items<double>(), " y =", run.start.at("y").items<double>());
}
```

Output

```text
start x = [3.5000]  y = [-1.5000]
```

### Example 2

`outcome`: where that run ended.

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
  const auto found = optim::scan([&](const Pack &x0) { return optim::optima(problem, x0, options); }, optim::grid_starts({{"x", {-4.0, 3.5}}, {"y", {-4.0, -1.5}}}));
  const auto &run = found.runs()[3];
  out.writeln("ended at x =", run.outcome.point.at("x").items<double>(), " y =", run.outcome.point.at("y").items<double>(), " objective =", run.outcome.value);
}
```

Output

```text
ended at x = [3.5844]  y = [-1.8481]  objective = 0.0000
```

### Example 3

`failed`: a solver that raises an error for one start.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto found = optim::scan(
      [](const Pack &x0) -> optim::ScanOutcome {
        if (x0.at("x").items<double>()[0] > 1.5) pluss::throw_error("start out of range");
        optim::ScanOutcome result;
        result.point = x0;
        result.value = 0.0;
        result.converged = true;
        return result;
      },
      optim::grid_starts({{"x", {1.0, 2.0}}}));
  for (const auto &run : found.runs()) out.writeln("start =", run.start.at("x").items<double>(), " failed =", run.failed, " message :", run.outcome.message);
}
```

Output

```text
start = [1.0000]  failed = false  message : 
start = [2.0000]  failed = true  message : start out of range
```

## See Also

- [`ScanResult::runs`](ScanResult/runs.md): the list of runs.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ScanResult.html">
    <span class="label">Previous</span>
    <span class="title">ScanResult</span>
  </a>
  <a class="next-link" href="ScanSolution.html">
    <span class="label">Next</span>
    <span class="title">ScanSolution</span>
  </a>
</div>
<!-- apiref:nav:end -->
