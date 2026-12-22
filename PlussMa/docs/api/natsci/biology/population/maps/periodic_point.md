# `maps::periodic_point`

[Back to Population maps](../maps.md)

Find a point of a period-`p` cycle by Newton's method and the cycle's stability multiplier.

## Signature

```cpp
maps::Cycle maps::periodic_point(
    const maps::Map& f,
    const maps::Map& df,
    const pluss::Series& guess,
    std::int64_t period,
    double tolerance = 1e-13,
    std::int64_t max_iterations = 100);
```

## What It Does

Solves `f^p(x) = x` for a point on a cycle of length `p` by Newton's method, using the chain rule for the derivative of `f^p`. Unlike [`maps::attractor`](attractor.md), it finds unstable cycles as well as stable ones. The result also carries the cycle multiplier `prod f'(x_i)` around the cycle: a magnitude below 1 means the cycle is stable, above 1 unstable, and exactly 0 marks a superstable cycle.

## Parameters

`f`
: The map `x -> f(x)` as a callable taking and returning a `Series`, such as `[](const pluss::Series& x) { return maps::logistic(x, 3.2); }`. Every lane is advanced at once, so a `Series` coefficient inside `f` gives each lane its own parameter.

`df`
: The derivative of `f`, as a callable on `Series`.

`guess`
: Starting point of the search, any shape. Newton converges to the cycle nearest the guess, so start close.

`period`
: The cycle length `p`, at least 1. `period = 1` finds a fixed point.

`tolerance`
: Stop when the largest `|f^p(x) - x|` over all lanes falls below it.

`max_iterations`
: Newton iterations allowed. If exhausted, the result has `converged = false`.

## Returns

A `maps::Cycle` with fields:

| Field | Type | Meaning |
|---|---|---|
| `point` | `Series` | A point of the cycle, shaped like `guess`. |
| `multiplier` | `Series` | Product of `f'` around the cycle, shaped like `guess`. |
| `converged` | `bool` | True when the tolerance was met within `max_iterations`. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `period` is less than 1.

## Practical Examples

### Example 1

The fixed point of the logistic map at `r = 2.8` is `1 - 1/r`, with multiplier `2 - r`.

<!-- example: natsci/reference/maps/periodic_point_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 2.8); };
  const auto df = [](const pluss::Series &x) { return maps::logistic_derivative(x, 2.8); };
  const auto c = maps::periodic_point(f, df, pluss::make_series({0.5}), 1);
  out.writeln("point      =", c.point.items<double>(), " exact", 1.0 - 1.0 / 2.8);
  out.writeln("multiplier =", c.multiplier.items<double>(), " exact", 2.0 - 2.8);
  out.writeln("converged  =", c.converged);
}
```

Output

```text
point      = [0.6428571429]  exact 0.6428571429
multiplier = [-0.8000000000]  exact -0.8000000000
converged  = true
```
<!-- /example -->

### Example 2

The two-cycle at `r = 3.2` is unstable only if the multiplier leaves the unit interval; here it is `4 + 2r - r^2 = 0.16`, so the cycle is stable. The second point is `f` of the first.

<!-- example: natsci/reference/maps/periodic_point_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto df = [](const pluss::Series &x) { return maps::logistic_derivative(x, 3.2); };
  const auto c = maps::periodic_point(f, df, pluss::make_series({0.8}), 2);
  out.writeln("point 1    =", c.point.items<double>());
  out.writeln("point 2    =", f(c.point).items<double>());
  out.writeln("multiplier =", c.multiplier.items<double>(), " exact", 4.0 + 2.0 * 3.2 - 3.2 * 3.2);
}
```

Output

```text
point 1    = [0.7994554905]
point 2    = [0.5130445095]
multiplier = [0.1600000000]  exact 0.1600000000
```
<!-- /example -->

### Example 3

An unstable cycle that iteration never reaches: at `r = 3.9` the fixed point has multiplier `2 - r`, whose magnitude exceeds 1, yet Newton finds it. Three guesses are solved at once.

<!-- example: natsci/reference/maps/periodic_point_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.9); };
  const auto df = [](const pluss::Series &x) { return maps::logistic_derivative(x, 3.9); };
  const auto c = maps::periodic_point(f, df, pluss::make_series({0.6, 0.7, 0.8}), 1);
  out.writeln("point      =", c.point.items<double>(), " exact", 1.0 - 1.0 / 3.9);
  out.writeln("multiplier =", c.multiplier.items<double>(), " exact", 2.0 - 3.9);
}
```

Output

```text
point      = [0.7435897436, 0.7435897436, 0.7435897436]  exact 0.7435897436
multiplier = [-1.9000000000, -1.9000000000, -1.9000000000]  exact -1.9000000000
```
<!-- /example -->

### Example 4

Limiting the iterations leaves `converged` false; a period below 1 is rejected.

<!-- example: natsci/reference/maps/periodic_point_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto df = [](const pluss::Series &x) { return maps::logistic_derivative(x, 3.2); };
  const auto c = maps::periodic_point(f, df, pluss::make_series({0.4}), 2, 1e-13, 2);
  out.writeln("converged after 2 iterations =", c.converged);
  try {
    maps::periodic_point(f, df, pluss::make_series({0.4}), 0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
converged after 2 iterations = false
natsci: maps::periodic_point: period must be positive
```
<!-- /example -->

## See Also

- [`maps::detect_period`](detect_period.md) finds the period to ask for.
- [`maps::superstable_parameter`](superstable_parameter.md) tunes the parameter so the multiplier is 0.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="detect_period.html">
    <span class="label">Previous</span>
    <span class="title">detect_period</span>
  </a>
  <a class="next-link" href="superstable_parameter.html">
    <span class="label">Next</span>
    <span class="title">superstable_parameter</span>
  </a>
</div>
<!-- apiref:nav:end -->
