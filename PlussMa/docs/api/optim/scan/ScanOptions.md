<!-- generated from ScanOptions.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `optim::ScanOptions`

How a scan merges solutions and runs: merge tolerance, parallel or in order, number of threads, whether unconverged runs count.

`ScanOptions` is the last argument of [`scan`](scan.md). The defaults suit most scans.

## Fields

| field | type | default | effect and when to change it |
|---|---|---|---|
| `merge_tolerance` | `double` | `1e-4` | Two converged runs are one solution when their objectives and every parameter agree within this fraction of one plus their size. Raise it to merge solutions that differ only by solver noise; lower it to tell close minima apart. |
| `parallel` | `bool` | `true` | Run the starts on the worker threads. Off: one after another on the calling thread. The runs and their order are the same either way. |
| `workers` | `std::int64_t` | `0` | At most this many threads at once; 0 uses all of them. Use 1 to keep a scan from competing with other work. |
| `keep_unconverged` | `bool` | `false` | Count a run that stopped without converging as a solution too. Off: only converged runs are listed in `solutions()`. |

### `merge_tolerance`

`double`, default `1e-4`.

The test is `|f_a - f_b| <= merge_tolerance * (1 + |f_a|)` on the objectives and `|x_a - x_b| <= merge_tolerance * (1 + |x_a|)` on every parameter. It does not change what the runs do, only how they are grouped. Negative values are refused.

### `parallel`

`bool`, default `true`.

The solver must be safe to call from several threads when this is on. The results are stored by start, so turning it off changes the time, not the answer.

### `workers`

`std::int64_t`, default `0`.

Limits the number of threads that run starts at once. It has no effect when `parallel` is off.

### `keep_unconverged`

`bool`, default `false`.

A run that raised an error, or whose objective is not a finite number, is never listed, whatever this is set to.

## Guidance

Leave the defaults unless a scan lists the same minimum twice (raise `merge_tolerance`), lists two nearby minima as one (lower it), or has to share the machine (set `workers`). Set `keep_unconverged` when a solver rarely reports convergence on your problem and you want to see where the runs stopped.

## Practical Examples

### Example 1

`merge_tolerance`. The four minima are far apart, so the default keeps them; a tolerance of 10 treats them as one.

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
  optim::ScanOptions coarse;
  coarse.merge_tolerance = 10.0;
  out.writeln("default :", optim::scan(solve, starts).solutions().size(), "solutions");
  out.writeln("merge_tolerance = 10 :", optim::scan(solve, starts, coarse).solutions().size(), "solution");
}
```

Output

```text
default : 4 solutions
merge_tolerance = 10 : 1 solution
```

### Example 2

`parallel`. Off, the scan runs the starts one after another and returns the same runs.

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
  out.writeln("parallel :", optim::scan(solve, starts).converged(), "converged");
  out.writeln("in order :", optim::scan(solve, starts, in_order).converged(), "converged");
}
```

Output

```text
parallel : 16 converged
in order : 16 converged
```

### Example 3

`workers`. A single worker runs one start at a time on the pool and gives the same answer.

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
  optim::ScanOptions one;
  one.workers = 1;
  out.writeln("workers = 1 :", optim::scan(solve, starts, one).solutions().size(), "solutions");
}
```

Output

```text
workers = 1 : 4 solutions
```

### Example 4

`keep_unconverged`. With one iteration allowed no run converges, so by default there is no solution; with the option on, the points where the runs stopped are listed.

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
  const auto starts = optim::grid_starts({{"x", {-4.0, -1.0, 1.0, 4.0}}, {"y", {-4.0, -1.0, 1.0, 4.0}}});
  auto solve = [&](const Pack &x0) { return optim::optima(problem, x0, options); };
  optim::ScanOptions keep;
  keep.keep_unconverged = true;
  out.writeln("default :", optim::scan(solve, starts).solutions().size(), "solutions");
  out.writeln("keep_unconverged :", optim::scan(solve, starts, keep).solutions().size(), "points");
}
```

Output

```text
default : 0 solutions
keep_unconverged : 16 points
```

## See Also

- [`scan`](scan.md): the function that takes it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="ScanOutcome.html">
    <span class="label">Next</span>
    <span class="title">ScanOutcome</span>
  </a>
</div>
<!-- apiref:nav:end -->
