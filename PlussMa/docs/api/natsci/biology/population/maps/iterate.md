# `maps::iterate`

[Back to Population maps](../maps.md)

Advance a population map a fixed number of steps.

## Signature

```cpp
pluss::Series maps::iterate(
    const maps::Map& f,
    const pluss::Series& x0,
    std::int64_t steps);
```

## What It Does

A discrete-time population map has the form `x_{t+1} = f(x_t)`. `iterate` applies `f` to every lane `steps` times and returns the state at that step. Call it to find where a population ends up, or to take a burn-in before sampling. Pass `steps = 0` to get the starting state back. Because `f` receives the whole `Series`, one call follows a batch of initial densities or a sweep of parameters together.

## Parameters

`f`
: The map `x -> f(x)` as a callable taking and returning a `Series`, such as `[](const pluss::Series& x) { return maps::logistic(x, 3.2); }`. Every lane is advanced at once, so a `Series` coefficient inside `f` gives each lane its own parameter.

`x0`
: Initial states. Any shape; the result has the same shape.

`steps`
: Number of applications of `f`, zero or more. More steps move further along the orbit.

## Returns

A `Series` shaped like `x0` holding `f^steps(x0)`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `steps` is negative.

## Practical Examples

### Example 1

Three starting densities of the logistic map at `r = 2.8` all converge to the fixed point `1 - 1/r`.

<!-- example: natsci/reference/maps/iterate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 2.8); };
  const auto x0 = pluss::make_series({0.1, 0.5, 0.9});
  out.writeln("x0        =", x0.items<double>());
  out.writeln("x(200)    =", maps::iterate(f, x0, 200).items<double>());
  out.writeln("1 - 1 / r =", 1.0 - 1.0 / 2.8);
}
```

Output

```text
x0        = [0.10000000, 0.50000000, 0.90000000]
x(200)    = [0.64285714, 0.64285714, 0.64285714]
1 - 1 / r = 0.64285714
```
<!-- /example -->

### Example 2

The orbit step by step from one start; `steps = 0` returns the start.

<!-- example: natsci/reference/maps/iterate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto f = [](const pluss::Series &x) { return maps::ricker(x, 1.8, 1.0); };
  const auto x0 = pluss::make_series({0.1});
  for (int steps : {0, 1, 2, 3, 5, 10, 50})
    out.writeln("steps =", steps, " x =", maps::iterate(f, x0, steps).items<double>());
}
```

Output

```text
steps = 0  x = [0.100000]
steps = 1  x = [0.505309]
steps = 2  x = [1.231039]
steps = 3  x = [0.812197]
steps = 5  x = [0.886986]
steps = 10  x = [1.035371]
steps = 50  x = [1.000005]
```
<!-- /example -->

### Example 3

A parameter sweep in one call: the logistic map at four growth rates, with the coefficient given as a `Series`. After 1000 steps two consecutive states show whether the orbit has settled to one value or alternates.

<!-- example: natsci/reference/maps/iterate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto r = pluss::make_series({2.8, 3.2, 3.5, 3.9});
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto x0 = r.mul(0.0).add(0.3);
  const auto a = maps::iterate(f, x0, 1000);
  out.writeln("r        =", r.items<double>());
  out.writeln("x(1000)  =", a.items<double>());
  out.writeln("x(1001)  =", f(a).items<double>());
}
```

Output

```text
r        = [2.800000, 3.200000, 3.500000, 3.900000]
x(1000)  = [0.642857, 0.799455, 0.382820, 0.591838]
x(1001)  = [0.642857, 0.513045, 0.826941, 0.942106]
```
<!-- /example -->

### Example 4

A negative step count is rejected.

<!-- example: natsci/reference/maps/iterate_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 2.8); };
  try {
    maps::iterate(f, pluss::make_series({0.3}), -1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: maps::iterate: steps must be non-negative
```
<!-- /example -->

## See Also

- [`maps::attractor`](attractor.md) keeps a run of states after a burn-in.
- [`maps::lyapunov`](lyapunov.md) measures how orbits separate.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="attractor.html">
    <span class="label">Next</span>
    <span class="title">attractor</span>
  </a>
</div>
<!-- apiref:nav:end -->
