<!-- generated from failed.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 68bd6d1580c6 -->

# `optim::ScanResult::failed`

[Back to `optim::ScanResult`](../ScanResult.md)

How many runs raised an error.

## Signature

```cpp
std::int64_t optim::ScanResult::failed() const noexcept;
```

## What It Does

A solver that raises a `pluss::Error` for a start does not stop the scan; the run is marked failed and the message is kept in its outcome. `failed()` counts them. A run that simply did not converge is not failed.

## Parameters

None.

## Returns

The number of failed runs.

## Errors

None.

## Practical Examples

The examples read the result of a scan over a function with four minima.

### Example 1

No run fails on this problem.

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
  out.writeln("failed =", found.failed());
}
```

Output

```text
failed = 0
```

### Example 2

A solver that raises an error for part of the grid.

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
        if (x0.at("x").items<double>()[0] < 0.0) pluss::throw_error("negative start");
        optim::ScanOutcome result;
        result.point = x0;
        result.value = 1.0;
        result.converged = true;
        return result;
      },
      optim::grid_starts({{"x", {-2.0, -1.0, 1.0, 2.0}}}));
  out.writeln("failed =", found.failed(), " converged =", found.converged());
}
```

Output

```text
failed = 2  converged = 2
```

### Example 3

Failed and converged do not add up to the runs when some runs stop without converging.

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
  out.writeln("runs =", found.runs().size(), " converged =", found.converged(), " failed =", found.failed());
}
```

Output

```text
runs = 16  converged = 0  failed = 0
```

## See Also

- [`ScanResult`](../ScanResult.md): the type.
- [`scan`](../scan.md): produces it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="converged.html">
    <span class="label">Previous</span>
    <span class="title">converged</span>
  </a>
  <a class="next-link" href="runs.html">
    <span class="label">Next</span>
    <span class="title">runs</span>
  </a>
</div>
<!-- apiref:nav:end -->
