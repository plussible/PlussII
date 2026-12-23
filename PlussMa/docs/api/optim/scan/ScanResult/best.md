<!-- generated from best.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 19a8d344b4f2 -->

# `optim::ScanResult::best`

[Back to `optim::ScanResult`](../ScanResult.md)

The lowest-objective solution.

## Signature

```cpp
const optim::ScanSolution &optim::ScanResult::best() const;
```

## What It Does

The first entry of `solutions()`. Because a local solver can end in a local minimum, this is the best of the minima that the starts found, not a proof that nothing lower exists.

## Parameters

None.

## Returns

A reference to the best [`ScanSolution`](../ScanSolution.md).

## Errors

- `optim::scan: no run converged, so there is no best solution (see runs() for what each start did)`: `solutions()` is empty.

## Practical Examples

The examples read the result of a scan over a function with four minima.

### Example 1

The best solution of a scan.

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
  out.writeln("best objective =", found.best().value);
  out.writeln("at x =", found.best().point.at("x").items<double>(), " y =", found.best().point.at("y").items<double>());
}
```

Output

```text
best objective = 0.0000
at x = [3.5844]  y = [-1.8481]
```

### Example 2

Using the best point to start a final, tighter solve.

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
  optim::OptimaOptions tight;
  tight.sequential_qp.optimality_tolerance = 1e-10;
  const auto refined = optim::optima(problem, found.best().point, tight);
  out.writeln("refined objective =", refined.evaluation.value.item<double>());
}
```

Output

```text
refined objective = 0.0000
```

### Example 3

Errors: with no converged run there is no best solution.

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
  options.sequential_qp.max_iterations = 1;
  const auto found = optim::scan([&](const Pack &x0) { return optim::optima(problem, x0, options); }, optim::grid_starts({{"x", {-4.0, -1.0, 1.0, 4.0}}, {"y", {-4.0, -1.0, 1.0, 4.0}}}));
  try {
    found.best();
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
optim::scan: no run converged, so there is no best solution (see runs() for what each start did)
```

## See Also

- [`ScanResult`](../ScanResult.md): the type.
- [`scan`](../scan.md): produces it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
  <a class="next-link" href="converged.html">
    <span class="label">Next</span>
    <span class="title">converged</span>
  </a>
</div>
<!-- apiref:nav:end -->
