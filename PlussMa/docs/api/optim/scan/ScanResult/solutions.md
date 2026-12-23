<!-- generated from solutions.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4a73514da8b8 -->

# `optim::ScanResult::solutions`

[Back to `optim::ScanResult`](../ScanResult.md)

The distinct solutions, lowest objective first.

## Signature

```cpp
const std::vector<optim::ScanSolution> &optim::ScanResult::solutions() const noexcept;
```

## What It Does

Only converged runs are listed (unless `keep_unconverged` was set), and runs that ended at the same place within `merge_tolerance` are one entry, with a count. It is empty when no run converged.

## Parameters

None.

## Returns

A reference to the vector of [`ScanSolution`](../ScanSolution.md).

## Errors

None.

## Practical Examples

The examples read the result of a scan over a function with four minima.

### Example 1

The four solutions of the function, each with how many starts reached it.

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
  for (const auto &s : found.solutions()) {
    out.writeln("x =", s.point.at("x").items<double>(), " y =", s.point.at("y").items<double>(), " objective =", s.value, " reached by", s.reached, "runs");
  }
}
```

Output

```text
x = [3.5844]  y = [-1.8481]  objective = 0.0000  reached by 3 runs
x = [-2.8051]  y = [3.1313]  objective = 0.0000  reached by 4 runs
x = [-3.7793]  y = [-3.2832]  objective = 0.0000  reached by 4 runs
x = [3.0000]  y = [2.0000]  objective = 0.0000  reached by 5 runs
```

### Example 2

The number of distinct solutions.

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
  out.writeln("distinct solutions =", found.solutions().size());
}
```

Output

```text
distinct solutions = 4
```

### Example 3

Empty when nothing converged: one iteration is not enough for any run.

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
  out.writeln("solutions =", found.solutions().size(), " converged =", found.converged());
}
```

Output

```text
solutions = 0  converged = 0
```

## See Also

- [`ScanResult`](../ScanResult.md): the type.
- [`scan`](../scan.md): produces it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="runs.html">
    <span class="label">Previous</span>
    <span class="title">runs</span>
  </a>
</div>
<!-- apiref:nav:end -->
