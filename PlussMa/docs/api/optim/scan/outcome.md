<!-- generated from outcome.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 000000000000 -->

# `optim::outcome`

Turns the result of an `optima` run into the `ScanOutcome` that `scan` gathers.

## Signature

```cpp
optim::ScanOutcome optim::outcome(const optim::OptimaState &state);
```

## What It Does

`scan` compares runs by a small common record, [`ScanOutcome`](ScanOutcome.md): the final point, objective, whether the run converged, the counts, the constraint violation and the message. `outcome` fills it from what `optima` returns. A solver that returns the `OptimaState` directly is converted for you, so you call `outcome` yourself only to look at the record or to build one inside a solver that does more than call `optima`. A run counts as converged when `state.exit_flag` is `Converged`.

## Parameters

`state`
: The result of `optima`.

## Returns

The record described on the [`ScanOutcome`](ScanOutcome.md) page.

## Errors

None.

## Practical Examples

The examples show the record of a converged run, a constrained run and a run that stops early.

### Example 1

The record of a converged run on a function with minima at known places.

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
  const auto result = optim::outcome(optim::optima(himmelblau(), optim::grid_starts({{"x", {3.5}}, {"y", {-1.5}}})[0]));
  out.writeln("converged =", result.converged);
  out.writeln("objective =", result.value);
  out.writeln("point x =", result.point.at("x").items<double>(), " y =", result.point.at("y").items<double>());
  out.writeln("iterations =", result.iterations, " evaluations =", result.evaluations);
}
```

Output

```text
converged = true
objective = 0.0000
point x = [3.5844]  y = [-1.8481]
iterations = 6  evaluations = 14
```

### Example 2

A constrained run: `violation` is the largest constraint violation at the point, and it is at most the constraint tolerance when the run converged.

```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

namespace optim = pluss::subsp::math::optim;
using Pack = optim::ParameterPack<pluss::Series>;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  optim::ConstrainedProblem problem;
  problem.objective.autodiff = [](const Pack &p) { return (p.at("x") - 3.0).square().sum(); };
  problem.nonlinear.inequality = [](const Pack &p) { return p.at("x").sum() - 1.0; };
  const auto result = optim::outcome(optim::optima(problem, optim::grid_starts({{"x", {0.0}}})[0]));
  out.writeln("point =", result.point.at("x").items<double>(), " violation =", result.violation, " converged =", result.converged);
}
```

Output

```text
point = [1.0000]  violation = 0.0000  converged = true
```

### Example 3

A run stopped by its iteration limit does not count as converged, and the message says why.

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
  optim::OptimaOptions options;
  options.sequential_qp.max_iterations = 1;
  const auto result = optim::outcome(optim::optima(himmelblau(), optim::grid_starts({{"x", {-4.0}}, {"y", {-4.0}}})[0], options));
  out.writeln("converged =", result.converged);
  out.writeln("message :", result.message);
}
```

Output

```text
converged = false
message : maximum iterations reached diagnostic=iteration-limit measure=3.500e+01 reference=1.250e-01.
```

## See Also

- [`ScanOutcome`](ScanOutcome.md): the record it fills.
- [`scan`](scan.md): gathers outcomes.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="grid_starts.html">
    <span class="label">Previous</span>
    <span class="title">grid_starts</span>
  </a>
  <a class="next-link" href="sample_starts.html">
    <span class="label">Next</span>
    <span class="title">sample_starts</span>
  </a>
</div>
<!-- apiref:nav:end -->
