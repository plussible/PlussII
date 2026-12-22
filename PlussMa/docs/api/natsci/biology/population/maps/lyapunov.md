# `maps::lyapunov`

[Back to Population maps](../maps.md)

The Lyapunov exponent of a population map along its orbit.

## Signature

```cpp
pluss::Series maps::lyapunov(
    const maps::Map& f,
    const maps::Map& df,
    const pluss::Series& x0,
    std::int64_t burn,
    std::int64_t steps);
```

## What It Does

The Lyapunov exponent is the average rate at which nearby orbits separate:

```{math}
\lambda = \frac{1}{n} \sum_{t=1}^{n} \ln \left| f'(x_t) \right|,
```

evaluated along the orbit after `burn` steps. A negative exponent means the orbit settles to a stable fixed point or cycle, zero marks a bifurcation, and a positive exponent means chaos. Chaotic orbits are sensitive to rounding, so only the exponent itself, not individual states, is meaningful there.

## Parameters

`f`
: The map `x -> f(x)` as a callable taking and returning a `Series`, such as `[](const pluss::Series& x) { return maps::logistic(x, 3.2); }`. Every lane is advanced at once, so a `Series` coefficient inside `f` gives each lane its own parameter.

`df`
: The derivative `f'(x)` as a callable, such as `maps::logistic_derivative`. It must match `f` and any parameter used inside it.

`x0`
: Initial states, any shape.

`burn`
: Steps discarded before averaging. Increase it to let the orbit reach its attractor.

`steps`
: Number of states averaged, at least 1. More steps reduce the sampling error.

## Returns

A `Series` shaped like `x0`, one exponent per lane.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `steps` is not positive.

## Practical Examples

### Example 1

The exponent across the period-doubling route: negative on stable orbits, near zero at the doubling points and positive in chaos. At `r = 2.8` it equals `ln |2 - r|`, and at `r = 4` it equals `ln 2`.

<!-- example: natsci/reference/maps/lyapunov_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto r = pluss::make_series({2.8, 3.2, 3.5, 3.83, 3.9, 4.0});
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto df = [&](const pluss::Series &x) { return maps::logistic_derivative(x, r); };
  out.writeln("r      =", r.items<double>());
  out.writeln("lambda =", maps::lyapunov(f, df, r.mul(0.0).add(0.3123), 1000, 20000).items<double>());
  out.writeln("ln|2 - 2.8| =", std::log(0.8), " ln 2 =", std::log(2.0));
}
```

Output

```text
r      = [2.8000, 3.2000, 3.5000, 3.8300, 3.9000, 4.0000]
lambda = [-0.2231, -0.9163, -0.8725, -0.3695, 0.4975, 0.6931]
ln|2 - 2.8| = -0.2231  ln 2 = 0.6931
```
<!-- /example -->

### Example 2

A monotone map is never chaotic: the Beverton-Holt exponent equals `-ln R0`, the log of the slope at the equilibrium.

<!-- example: natsci/reference/maps/lyapunov_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto r0 = pluss::make_series({1.5, 2.0, 4.0});
  const auto f = [&](const pluss::Series &x) { return maps::beverton_holt(x, r0, 1.0); };
  const auto df = [&](const pluss::Series &x) { return maps::beverton_holt_derivative(x, r0, 1.0); };
  const auto lam = maps::lyapunov(f, df, r0.mul(0.0).add(0.2), 500, 500);
  out.writeln("R0     =", r0.items<double>());
  out.writeln("lambda =", lam.items<double>());
  out.writeln("-ln R0 =", r0.log().neg().items<double>());
}
```

Output

```text
R0     = [1.500000, 2.000000, 4.000000]
lambda = [-0.405465, -0.693147, -1.386294]
-ln R0 = [-0.405465, -0.693147, -1.386294]
```
<!-- /example -->

### Example 3

The exponent of the chaotic logistic map at `r = 4` converges to `ln 2` as the averaging length grows.

<!-- example: natsci/reference/maps/lyapunov_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 4.0); };
  const auto df = [](const pluss::Series &x) { return maps::logistic_derivative(x, 4.0); };
  const auto x0 = pluss::make_series({0.3123});
  for (std::int64_t steps : {100, 1000, 10000, 100000})
    out.writeln("steps =", steps, " lambda =", maps::lyapunov(f, df, x0, 1000, steps).items<double>());
  out.writeln("ln 2 =", std::log(2.0));
}
```

Output

```text
steps = 100  lambda = [0.6923]
steps = 1000  lambda = [0.6932]
steps = 10000  lambda = [0.6931]
steps = 100000  lambda = [0.6931]
ln 2 = 0.6931
```
<!-- /example -->

### Example 4

A step count of zero is rejected.

<!-- example: natsci/reference/maps/lyapunov_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.9); };
  const auto df = [](const pluss::Series &x) { return maps::logistic_derivative(x, 3.9); };
  try {
    maps::lyapunov(f, df, pluss::make_series({0.3}), 100, 0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: maps::lyapunov: steps must be positive
```
<!-- /example -->

## See Also

- [`maps::attractor`](attractor.md) shows the orbit whose stability the exponent measures.
- [`maps::periodic_point`](periodic_point.md) gives the multiplier of one cycle exactly.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="attractor.html">
    <span class="label">Previous</span>
    <span class="title">attractor</span>
  </a>
  <a class="next-link" href="detect_period.html">
    <span class="label">Next</span>
    <span class="title">detect_period</span>
  </a>
</div>
<!-- apiref:nav:end -->
