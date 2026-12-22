# `maps::detect_period`

[Back to Population maps](../maps.md)

The period of the cycle in a sampled attractor.

## Signature

```cpp
pluss::Series maps::detect_period(
    const pluss::Series& orbit,
    std::int64_t max_period,
    double tol);
```

## What It Does

Takes a sample from [`maps::attractor`](attractor.md) and returns, for each lane, the smallest period `p <= max_period` for which `|x_{t+p} - x_t| <= tol` over the whole sample. A fixed point has period 1, a two-cycle period 2, and so on. A lane with no such `p`, which means chaos or a period above `max_period`, gets 0. Use it to colour a bifurcation diagram or to locate where the period doubles.

## Parameters

`orbit`
: An attractor sample whose last axis holds consecutive states, as returned by `maps::attractor`. Its last axis must be longer than `max_period`.

`max_period`
: The largest period searched. Raise it to find longer cycles; the sample must grow with it.

`tol`
: Largest difference between a state and the state `p` steps later that still counts as a repeat. Loosen it for a sample taken before the orbit has fully settled, tighten it to refuse near-repeats.

## Returns

A Float64 `Series` with the trailing axis removed; each value is a period, or 0 where none was found.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the last axis of `orbit` is not longer than `max_period`.

## Practical Examples

### Example 1

A single orbit: the logistic map at `r = 3.2` has period 2.

<!-- example: natsci/reference/maps/detect_period_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto orbit = maps::attractor(f, pluss::make_series({0.3}), 1000, 64);
  out.writeln("period =", maps::detect_period(orbit, 16, 1e-9).items<double>());
}
```

Output

```text
period = [2]
```
<!-- /example -->

### Example 2

The period along the route to chaos: 1, 2, 4, 8, then 0 for chaos (and for a period above the search limit).

<!-- example: natsci/reference/maps/detect_period_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto r = pluss::make_series({2.8, 3.2, 3.5, 3.55, 3.9});
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto orbit = maps::attractor(f, r.mul(0.0).add(0.3), 5000, 64);
  out.writeln("r      =", r.items<double>());
  out.writeln("period =", maps::detect_period(orbit, 16, 1e-6).items<double>());
}
```

Output

```text
r      = [2.80, 3.20, 3.50, 3.55, 3.90]
period = [1.00, 2.00, 4.00, 8.00, 0.00]
```
<!-- /example -->

### Example 3

The tolerance: the same sample is read as periodic with a loose tolerance and as not periodic with a very tight one.

<!-- example: natsci/reference/maps/detect_period_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto orbit = maps::attractor(f, pluss::make_series({0.3}), 10, 64);
  const std::vector<std::pair<const char *, double>> tolerances = {{"1e-1", 1e-1}, {"1e-2", 1e-2}, {"1e-3", 1e-3}, {"1e-9", 1e-9}};
  for (const auto &[label, tol] : tolerances)
    out.writeln("tol =", label, " period =", maps::detect_period(orbit, 8, tol).items<double>());
}
```

Output

```text
tol = 1e-1  period = [2]
tol = 1e-2  period = [0]
tol = 1e-3  period = [0]
tol = 1e-9  period = [0]
```
<!-- /example -->

### Example 4

A sample no longer than the search limit is rejected.

<!-- example: natsci/reference/maps/detect_period_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto orbit = maps::attractor(f, pluss::make_series({0.3}), 100, 8);
  try {
    maps::detect_period(orbit, 8, 1e-9);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: maps::detect_period: the sample must be longer than max_period
```
<!-- /example -->

## See Also

- [`maps::attractor`](attractor.md) produces the sample.
- [`maps::periodic_point`](periodic_point.md) locates the cycle exactly once the period is known.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lyapunov.html">
    <span class="label">Previous</span>
    <span class="title">lyapunov</span>
  </a>
  <a class="next-link" href="periodic_point.html">
    <span class="label">Next</span>
    <span class="title">periodic_point</span>
  </a>
</div>
<!-- apiref:nav:end -->
