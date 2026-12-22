# `com::classify`

[Back to Community ecology](../community.md)

Classify a singular strategy: convergence stable, evolutionarily stable, a branching point.

## Signature

```cpp
com::SingularClassification com::classify(
    const com::Fitness& f,
    const pluss::Series& x_star,
    double h = 1e-3);
```

## What It Does

At a singular strategy `x*` (zero selection gradient) the second derivatives `f_yy` and `f_xy` of the invasion fitness decide the outcome. The point attracts nearby strategies when `f_xy + f_yy < 0` (convergence stable) and resists invasion when `f_yy < 0` (evolutionarily stable). A convergence-stable point that mutants can invade (`f_yy > 0`) is an evolutionary branching point, where the population splits in two.

A resident `x` and a rare mutant `y` compete through a Gaussian kernel of width `sigma_a` over a Gaussian carrying capacity of width `sigma_k = 1`, so the fitness of the mutant is `f(y, x) = 1 - alpha(y - x) K(x) / K(y)`. At `x* = 0` it gives `f_yy = 1 / sigma_a^2 - 1 / sigma_k^2`, so the point is a branching point exactly when `sigma_a < sigma_k`.

## Parameters

`f`
: Invasion fitness `(mutant, resident) -> Series`.

`x_star`
: The strategies to classify, any shape; they should be singular.

`h`
: Step of the second differences. The default suits smooth fitness functions.

## Returns

`com::SingularClassification` with fields:

| Field | Type | Meaning |
|---|---|---|
| `convergence_stable` | Bool `Series` | `f_xy + f_yy < 0`: nearby strategies evolve towards the point. |
| `evolutionarily_stable` | Bool `Series` | `f_yy < 0`: no mutant can invade the resident at the point. |
| `branching` | Bool `Series` | Convergence stable but invadable (`f_yy > 0`): an evolutionary branching point. |
| `css` | Bool `Series` | Convergence stable and evolutionarily stable. |

## Errors

None are raised.

## Practical Examples

### Example 1

Kernel width 0.5 against carrying-capacity width 1: the singular point `x = 0` is convergence stable but invadable, a branching point.

<!-- example: natsci/reference/community/classify_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const double sigma_k = 1.0;
  const auto sigma_a = pluss::make_series({0.5});
  const auto carrying = [&](const pluss::Series &x) { return x.square().div(2.0 * sigma_k * sigma_k).neg().exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    const auto alpha = mutant.sub(resident).square().div(sigma_a.square().mul(2.0)).neg().exp();
    return alpha.mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto c = com::classify(fitness, pluss::make_series({0.0}));
  out.writeln("convergence stable    =", c.convergence_stable.items<bool>());
  out.writeln("evolutionarily stable =", c.evolutionarily_stable.items<bool>());
  out.writeln("branching             =", c.branching.items<bool>());
  out.writeln("css                   =", c.css.items<bool>());
}
```

Output

```text
convergence stable    = [true]
evolutionarily stable = [false]
branching             = [true]
css                   = [false]
```
<!-- /example -->

### Example 2

Three kernel widths at once: narrow kernels branch, wide ones give a continuously stable strategy. The change occurs at `sigma_a = sigma_k = 1`.

<!-- example: natsci/reference/community/classify_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const double sigma_k = 1.0;
  const auto sigma_a = pluss::make_series({0.5, 0.9, 1.1, 2.0});
  const auto carrying = [&](const pluss::Series &x) { return x.square().div(2.0 * sigma_k * sigma_k).neg().exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    const auto alpha = mutant.sub(resident).square().div(sigma_a.square().mul(2.0)).neg().exp();
    return alpha.mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto c = com::classify(fitness, sigma_a.mul(0.0));
  out.writeln("sigma_a  =", sigma_a.items<double>());
  out.writeln("branching =", c.branching.items<bool>());
  out.writeln("css       =", c.css.items<bool>());
  out.writeln("f_yy exact =", sigma_a.square().reciprocal().sub(1.0 / (sigma_k * sigma_k)).items<double>());
}
```

Output

```text
sigma_a  = [0.50, 0.90, 1.10, 2.00]
branching = [true, true, false, false]
css       = [false, false, true, true]
f_yy exact = [3.00, 0.23, -0.17, -0.75]
```
<!-- /example -->

### Example 3

At a strategy that is not singular the classification still reports the second derivatives' signs; here `x = 0.8` with wide kernels.

<!-- example: natsci/reference/community/classify_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const double sigma_k = 1.0;
  const auto sigma_a = pluss::make_series({2.0});
  const auto carrying = [&](const pluss::Series &x) { return x.square().div(2.0 * sigma_k * sigma_k).neg().exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    const auto alpha = mutant.sub(resident).square().div(sigma_a.square().mul(2.0)).neg().exp();
    return alpha.mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto c = com::classify(fitness, pluss::make_series({0.8}));
  out.writeln("convergence stable =", c.convergence_stable.items<bool>(), " evolutionarily stable =", c.evolutionarily_stable.items<bool>());
}
```

Output

```text
convergence stable = [true]  evolutionarily stable = [true]
```
<!-- /example -->

## See Also

- [`com::singular_strategy`](singular_strategy.md) locates the point.
- [`com::selection_gradient`](selection_gradient.md) is the first-order condition.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="selection_gradient.html">
    <span class="label">Previous</span>
    <span class="title">selection_gradient</span>
  </a>
  <a class="next-link" href="singular_strategy.html">
    <span class="label">Next</span>
    <span class="title">singular_strategy</span>
  </a>
</div>
<!-- apiref:nav:end -->
