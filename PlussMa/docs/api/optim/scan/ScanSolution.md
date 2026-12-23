<!-- generated from ScanSolution.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# `optim::ScanSolution`

A distinct local solution found by a scan, with how many runs ended there.

`ScanResult::solutions()` returns the solutions lowest objective first; `ScanResult::best()` returns the first of them.

## Fields

| field | type | default | effect and when to change it |
|---|---|---|---|
| `point` | `optim::ScanStart` | `empty` | The parameters of the solution, taken from the first run that reached it. |
| `value` | `double` | `0` | The objective at `point`. |
| `reached` | `std::int64_t` | `0` | How many converged runs ended at this solution. |
| `first` | `std::int64_t` | `0` | The index of the first run (in the order of the starts) that reached it. |

### `point`

`optim::ScanStart`, default `empty`.

The first run to reach a solution fixes its point; later runs within the merge tolerance are counted but do not move it.

### `value`

`double`, default `0`.

The same objective that `ScanOutcome::value` held for that run.

### `reached`

`std::int64_t`, default `0`.

A solution reached by many starts is a wide basin; a solution reached once is easy to miss.

### `first`

`std::int64_t`, default `0`.

Use it with `runs()` to find the start that led here.

## Guidance

A large `reached` count compared with the others says how likely a single start is to land there.

## Practical Examples

### Example 1

`point`: where the best solution is.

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
  const auto &best = found.best();
  out.writeln("x =", best.point.at("x").items<double>(), " y =", best.point.at("y").items<double>());
}
```

Output

```text
x = [3.5844]  y = [-1.8481]
```

### Example 2

`value`: the objective at the best solution.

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
  const auto &best = found.best();
  out.writeln("value =", best.value);
}
```

Output

```text
value = 0.0000
```

### Example 3

`reached`: how many of the sixteen starts ended at each of the four solutions.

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
  for (const auto &s : found.solutions()) out.writeln("objective =", s.value, " reached =", s.reached);
}
```

Output

```text
objective = 0.0000  reached = 3
objective = 0.0000  reached = 4
objective = 0.0000  reached = 4
objective = 0.0000  reached = 5
```

### Example 4

`first`: the start that led to the best solution.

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
  const auto &best = found.best();
  const auto &run = found.runs()[static_cast<std::size_t>(best.first)];
  out.writeln("first run =", best.first, " began at x =", run.start.at("x").items<double>(), " y =", run.start.at("y").items<double>());
}
```

Output

```text
first run = 13  began at x = [4.0000]  y = [-1.0000]
```

## See Also

- [`ScanResult::solutions`](ScanResult/solutions.md): the list of solutions.
- [`ScanResult::best`](ScanResult/best.md): the first of them.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ScanRun.html">
    <span class="label">Previous</span>
    <span class="title">ScanRun</span>
  </a>
  <a class="next-link" href="grid_starts.html">
    <span class="label">Next</span>
    <span class="title">grid_starts</span>
  </a>
</div>
<!-- apiref:nav:end -->
