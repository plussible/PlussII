# `com::singular_strategy`

[Back to Community ecology](../community.md)

Find a singular strategy by Newton's method on the selection gradient.

## Signature

```cpp
pluss::Series com::singular_strategy(
    const com::Fitness& f,
    const pluss::Series& x0,
    double tolerance = 1e-10,
    std::int64_t max_iterations = 100,
    double h = 1e-4);
```

## What It Does

Solves `df/dy = 0` at `y = x` by Newton's method, with the derivative of the gradient by central differences. The result is where directional selection stops; classify it with [`com::classify`](classify.md). Every element of `x0` is a lane, so a set of starting strategies finds all singular points that are reachable.

## Parameters

`f`
: Invasion fitness `(mutant, resident) -> Series`.

`x0`
: Starting strategies, any shape; each converges to the nearest singular point.

`tolerance`
: Stop when the largest `|gradient|` falls below it.

`max_iterations`
: Newton iteration cap; the last iterate is returned if it is reached.

`h`
: Step of the finite difference used for the derivative of the gradient.

## Returns

A `Series` shaped like `x0`.

## Errors

None are raised; check the result with [`com::selection_gradient`](selection_gradient.md).

## Practical Examples

### Example 1

With the carrying capacity centred at 1, `K(x) = exp(-(x - 1)^2 / 2)`, the gradient is `-(x - 1)`, and Newton finds the singular strategy 1 from any start.

<!-- example: natsci/reference/community/singular_strategy_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto carrying = [](const pluss::Series &x) { return x.sub(1.0).square().mul(-0.5).exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    return mutant.sub(resident).square().mul(-0.5 / 0.25).exp().mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto x = com::singular_strategy(fitness, pluss::make_series({-2.0, 0.2, 3.0}));
  out.writeln("singular strategies =", x.items<double>());
  out.print_defaults(PrintOptions{}.sci(2));
  out.writeln("gradient there      =", com::selection_gradient(fitness, x).items<double>());
}
```

Output

```text
singular strategies = [1.00000000, 1.00000000, 1.00000000]
gradient there      = [0.00e+00, 0.00e+00, 0.00e+00]
```
<!-- /example -->

### Example 2

The singular strategy then classified: with the kernel narrower than the carrying capacity it is a branching point.

<!-- example: natsci/reference/community/singular_strategy_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto carrying = [](const pluss::Series &x) { return x.sub(1.0).square().mul(-0.5).exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    return mutant.sub(resident).square().mul(-0.5 / 0.25).exp().mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto x = com::singular_strategy(fitness, pluss::make_series({0.3}));
  const auto c = com::classify(fitness, x);
  out.writeln("x* =", x.items<double>(), " branching =", c.branching.items<bool>());
}
```

Output

```text
x* = [1.000000]  branching = [true]
```
<!-- /example -->

### Example 3

The iteration cap: with a cap of 0 the start is returned unchanged and the gradient there is large; the default cap converges.

<!-- example: natsci/reference/community/singular_strategy_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto fitness = [](const pluss::Series &mutant, const pluss::Series &resident) {
    return mutant.sub(resident).square().mul(-0.5 / 0.25).exp().mul(resident.sub(1.0).square().mul(-0.5).exp()).div(mutant.sub(1.0).square().mul(-0.5).exp()).neg().add(1.0);
  };
  const auto x0 = pluss::make_series({-4.0});
  out.writeln("gradient with no iterations =", com::selection_gradient(fitness, com::singular_strategy(fitness, x0, 1e-10, 0)).items<double>());
  out.writeln("gradient after the default  =", com::selection_gradient(fitness, com::singular_strategy(fitness, x0)).items<double>());
}
```

Output

```text
gradient with no iterations = [5.00e+00]
gradient after the default  = [0.00e+00]
```
<!-- /example -->

## See Also

- [`com::selection_gradient`](selection_gradient.md) is the function being solved.
- [`com::classify`](classify.md) classifies the result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="classify.html">
    <span class="label">Previous</span>
    <span class="title">classify</span>
  </a>
</div>
<!-- apiref:nav:end -->
