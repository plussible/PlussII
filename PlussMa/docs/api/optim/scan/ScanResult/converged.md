<!-- generated from converged.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0b1fe39b21da -->

# `optim::ScanResult::converged`

[Back to `optim::ScanResult`](../ScanResult.md)

How many runs converged.

## Signature

```cpp
std::int64_t optim::ScanResult::converged() const noexcept;
```

## What It Does

Counts the runs that did not raise an error and whose outcome says `converged`. Compare it with `runs().size()` to see how many starts led nowhere, and with the `reached` counts of the solutions, which add up to it.

## Parameters

None.

## Returns

The number of converged runs.

## Errors

None.

## Practical Examples

The examples read the result of a scan over a function with four minima.

### Example 1

All sixteen starts converge on this problem.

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
  out.writeln("converged =", found.converged(), "of", found.runs().size());
}
```

Output

```text
converged = 16 of 16
```

### Example 2

The counts of the solutions add up to the number of converged runs.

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
  std::int64_t total = 0;
  for (const auto &s : found.solutions()) total += s.reached;
  out.writeln("sum of reached =", total, " converged =", found.converged());
}
```

Output

```text
sum of reached = 16  converged = 16
```

### Example 3

Zero when the solver is given too few iterations.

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
  out.writeln("converged =", found.converged());
}
```

Output

```text
converged = 0
```

## See Also

- [`ScanResult`](../ScanResult.md): the type.
- [`scan`](../scan.md): produces it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="best.html">
    <span class="label">Previous</span>
    <span class="title">best</span>
  </a>
  <a class="next-link" href="failed.html">
    <span class="label">Next</span>
    <span class="title">failed</span>
  </a>
</div>
<!-- apiref:nav:end -->
