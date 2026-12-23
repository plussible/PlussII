<!-- generated from runs.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f1aced5783c8 -->

# `optim::ScanResult::runs`

[Back to `optim::ScanResult`](../ScanResult.md)

Every run of the scan, in the order of the starts.

## Signature

```cpp
const std::vector<optim::ScanRun> &optim::ScanResult::runs() const noexcept;
```

## What It Does

Use it to see what each start did, including starts that failed or did not converge, which `solutions()` leaves out. The run at position `i` is the one that began at `starts[i]`, whatever the number of threads.

## Parameters

None.

## Returns

A reference to the vector of [`ScanRun`](../ScanRun.md).

## Errors

None.

## Practical Examples

The examples read the result of a scan over a function with four minima.

### Example 1

One run per start, in order.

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
  out.writeln("runs =", found.runs().size());
  out.writeln("run 0 began at x =", found.runs()[0].start.at("x").items<double>(), " y =", found.runs()[0].start.at("y").items<double>());
}
```

Output

```text
runs = 16
run 0 began at x = [-4.0000]  y = [-4.0000]
```

### Example 2

Where each of the first four runs ended.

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
  for (std::size_t i = 0; i < 4; ++i) out.writeln("run", i, ": objective =", found.runs()[i].outcome.value, " converged =", found.runs()[i].outcome.converged);
}
```

Output

```text
run 0 : objective = 0.0000  converged = true
run 1 : objective = 0.0000  converged = true
run 2 : objective = 0.0000  converged = true
run 3 : objective = 0.0000  converged = true
```

### Example 3

Counting the iterations of every run.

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
  for (const auto &run : found.runs()) total += run.outcome.iterations;
  out.writeln("total iterations over", found.runs().size(), "runs =", total);
}
```

Output

```text
total iterations over 16 runs = 147
```

## See Also

- [`ScanResult`](../ScanResult.md): the type.
- [`scan`](../scan.md): produces it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="failed.html">
    <span class="label">Previous</span>
    <span class="title">failed</span>
  </a>
  <a class="next-link" href="solutions.html">
    <span class="label">Next</span>
    <span class="title">solutions</span>
  </a>
</div>
<!-- apiref:nav:end -->
