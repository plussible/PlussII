# `com::selection_gradient`

[Back to Community ecology](../community.md)

The fitness gradient `df/dy` of a rare mutant at the resident strategy, which drives adaptive evolution.

## Signature

```cpp
pluss::Series com::selection_gradient(
    const com::Fitness& f,
    const pluss::Series& x,
    double h = 1e-5);
```

## What It Does

In adaptive dynamics a rare mutant `y` in a resident population of strategy `x` has invasion fitness `f(y, x)`, zero at `y = x`. The strategy changes in the direction of `df/dy` at `y = x`, which is the canonical equation of adaptive dynamics up to a mutation-rate factor. The derivative is taken by a central difference. A zero gradient marks a singular strategy; see [`com::singular_strategy`](singular_strategy.md) and [`com::classify`](classify.md).

A resident `x` and a rare mutant `y` compete through a Gaussian kernel of width `sigma_a` over a Gaussian carrying capacity of width `sigma_k = 1`, so the fitness of the mutant is `f(y, x) = 1 - alpha(y - x) K(x) / K(y)`.

## Parameters

`f`
: Invasion fitness `(mutant, resident) -> Series`, elementwise over lanes.

`x`
: Resident strategies, any shape.

`h`
: Step of the central difference. The default suits smooth fitness functions.

## Returns

A `Series` shaped like `x`.

## Errors

None are raised.

## Practical Examples

### Example 1

With the kernel width 0.5 and carrying-capacity width 1, the gradient is `-x / sigma_k^2`: selection pushes the strategy towards 0, the peak of `K`.

<!-- example: natsci/reference/community/selection_gradient_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double sigma_k = 1.0;
  const auto sigma_a = pluss::make_series({0.5});
  const auto carrying = [&](const pluss::Series &x) { return x.square().div(2.0 * sigma_k * sigma_k).neg().exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    const auto alpha = mutant.sub(resident).square().div(sigma_a.square().mul(2.0)).neg().exp();
    return alpha.mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto x = pluss::make_series({-1.0, -0.5, 0.0, 0.5, 1.0});
  out.writeln("x        =", x.items<double>());
  out.writeln("gradient =", com::selection_gradient(fitness, x).items<double>());
  out.writeln("-x / sk^2 =", x.neg().div(sigma_k * sigma_k).items<double>());
}
```

Output

```text
x        = [-1.000000, -0.500000, 0.000000, 0.500000, 1.000000]
gradient = [1.000000, 0.500000, 0.000000, -0.500000, -1.000000]
-x / sk^2 = [1.000000, 0.500000, -0.000000, -0.500000, -1.000000]
```
<!-- /example -->

### Example 2

The gradient does not depend on the kernel width: three widths at `x = 0.5` give the same value.

<!-- example: natsci/reference/community/selection_gradient_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double sigma_k = 1.0;
  const auto sigma_a = pluss::make_series({0.3, 0.5, 2.0});
  const auto carrying = [&](const pluss::Series &x) { return x.square().div(2.0 * sigma_k * sigma_k).neg().exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    const auto alpha = mutant.sub(resident).square().div(sigma_a.square().mul(2.0)).neg().exp();
    return alpha.mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  out.writeln("gradient =", com::selection_gradient(fitness, sigma_a.mul(0.0).add(0.5)).items<double>());
}
```

Output

```text
gradient = [-0.500000, -0.500000, -0.500000]
```
<!-- /example -->

### Example 3

The step `h`: a coarse step changes the result only at the order of `h^2` for this smooth fitness.

<!-- example: natsci/reference/community/selection_gradient_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const double sigma_k = 1.0;
  const auto sigma_a = pluss::make_series({0.5});
  const auto carrying = [&](const pluss::Series &x) { return x.square().div(2.0 * sigma_k * sigma_k).neg().exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    const auto alpha = mutant.sub(resident).square().div(sigma_a.square().mul(2.0)).neg().exp();
    return alpha.mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto x = pluss::make_series({0.5});
  for (double h : {1e-1, 1e-2, 1e-3, 1e-5})
    out.writeln("h =", h, " error =", com::selection_gradient(fitness, x, h).sub(x.neg()).abs().items<double>());
}
```

Output

```text
h = 1.00e-01  error = [7.24e-03]
h = 1.00e-02  error = [7.29e-05]
h = 1.00e-03  error = [7.29e-07]
h = 1.00e-05  error = [8.00e-11]
```
<!-- /example -->

## See Also

- [`com::singular_strategy`](singular_strategy.md) finds where the gradient vanishes.
- [`com::classify`](classify.md) classifies such a point.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="r_star.html">
    <span class="label">Previous</span>
    <span class="title">r_star</span>
  </a>
  <a class="next-link" href="classify.html">
    <span class="label">Next</span>
    <span class="title">classify</span>
  </a>
</div>
<!-- apiref:nav:end -->
