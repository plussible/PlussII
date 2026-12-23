<!-- generated from ScanOutcome.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `optim::ScanOutcome`

What one solver run reports to a scan: its final point, objective, convergence flag, counts and message.

A solver given to [`scan`](scan.md) returns a `ScanOutcome` (or an `optima` result, which [`outcome`](outcome.md) converts). Every field has a default, so a solver of your own sets the ones it knows.

## Fields

| field | type | default | effect and when to change it |
|---|---|---|---|
| `point` | `optim::ScanStart` | `empty` | The final parameters, with the names and shapes of the start. |
| `value` | `double` | `NaN` | The objective at `point`. A run whose value is not finite is never listed as a solution. |
| `converged` | `bool` | `false` | Whether the solver reports convergence. Only converged runs are listed unless `keep_unconverged` is set. |
| `iterations` | `std::int64_t` | `0` | Iterations the solver took. |
| `evaluations` | `std::int64_t` | `0` | Objective evaluations the solver made. |
| `violation` | `double` | `0` | Largest constraint violation at `point`; 0 for a problem without constraints. |
| `message` | `std::string` | `empty` | The solver's reason for stopping, or the error text of a failed run. |

### `point`

`optim::ScanStart`, default `empty`.

The distinct-solution test compares these values across runs.

### `value`

`double`, default `NaN`.

Runs are ordered by this number.

### `converged`

`bool`, default `false`.

A solver of your own sets it to `true` when it reached its own stopping test.

### `iterations`

`std::int64_t`, default `0`.

Reported only; the scan does not use it.

### `evaluations`

`std::int64_t`, default `0`.

Reported only; the scan does not use it.

### `violation`

`double`, default `0`.

Reported only; a run with a large violation is not excluded.

### `message`

`std::string`, default `empty`.

Copied from the solver, or the error text when a run raised an error.

## Guidance

Set at least `point`, `value` and `converged` in a solver of your own; leave the rest at their defaults when the solver does not report them.

## Practical Examples

### Example 1

`point`: where the run ended.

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
  const auto start = optim::grid_starts({{"x", {3.5}}, {"y", {-1.5}}})[0];
  const auto result = optim::outcome(optim::optima(problem, start, options));
  out.writeln("point x =", result.point.at("x").items<double>(), " y =", result.point.at("y").items<double>());
}
```

Output

```text
point x = [3.5844]  y = [-1.8481]
```

### Example 2

`value`: the objective there. The function is zero at its minima.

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
  const auto start = optim::grid_starts({{"x", {3.5}}, {"y", {-1.5}}})[0];
  const auto result = optim::outcome(optim::optima(problem, start, options));
  out.writeln("value =", result.value);
}
```

Output

```text
value = 0.0000
```

### Example 3

`converged`: whether the solver reports convergence.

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
  const auto start = optim::grid_starts({{"x", {3.5}}, {"y", {-1.5}}})[0];
  const auto result = optim::outcome(optim::optima(problem, start, options));
  out.writeln("converged =", result.converged);
}
```

Output

```text
converged = true
```

### Example 4

`iterations`.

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
  const auto start = optim::grid_starts({{"x", {3.5}}, {"y", {-1.5}}})[0];
  const auto result = optim::outcome(optim::optima(problem, start, options));
  out.writeln("iterations =", result.iterations);
}
```

Output

```text
iterations = 6
```

### Example 5

`evaluations`.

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
  const auto start = optim::grid_starts({{"x", {3.5}}, {"y", {-1.5}}})[0];
  const auto result = optim::outcome(optim::optima(problem, start, options));
  out.writeln("evaluations =", result.evaluations);
}
```

Output

```text
evaluations = 14
```

### Example 6

`violation`: zero for a problem without constraints.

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
  const auto start = optim::grid_starts({{"x", {3.5}}, {"y", {-1.5}}})[0];
  const auto result = optim::outcome(optim::optima(problem, start, options));
  out.writeln("violation =", result.violation);
}
```

Output

```text
violation = 0.0000
```

### Example 7

`message`: why the solver stopped.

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
  const auto start = optim::grid_starts({{"x", {3.5}}, {"y", {-1.5}}})[0];
  const auto result = optim::outcome(optim::optima(problem, start, options));
  out.writeln("message :", result.message);
}
```

Output

```text
message : predicted objective improvement below tolerance at a feasible point
```

### Example 8

A solver of your own fills the fields it knows. This one reports a value and a flag and leaves the rest at their defaults.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  optim::ScanOutcome result;
  result.value = 2.5;
  result.converged = true;
  out.writeln("value =", result.value, " converged =", result.converged, " iterations =", result.iterations, " message length =", result.message.size());
}
```

Output

```text
value = 2.5000  converged = true  iterations = 0  message length = 0
```

## See Also

- [`scan`](scan.md): gathers outcomes.
- [`outcome`](outcome.md): fills one from an `optima` run.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ScanOptions.html">
    <span class="label">Previous</span>
    <span class="title">ScanOptions</span>
  </a>
  <a class="next-link" href="ScanResult.html">
    <span class="label">Next</span>
    <span class="title">ScanResult</span>
  </a>
</div>
<!-- apiref:nav:end -->
