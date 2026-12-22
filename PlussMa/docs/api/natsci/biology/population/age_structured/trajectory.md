# `age::trajectory`

[Back to Age-structured populations](../age_structured.md)

Advance an age-structured population and keep the density at every step.

## Signature

```cpp
pluss::Series age::trajectory(
    const pluss::Series& n0,
    const age::Model& model,
    const age::Grid& grid,
    std::int64_t steps);
```

## What It Does

Like [`age::simulate`](simulate.md) but returns the density at times `0, h, ..., steps * h`, stacked along a new axis before the age axis. Use it to plot the population against time or to read its total at every step with [`age::total`](total.md).

## Parameters

`n0`
: Initial age density `[..., A]`.

`model`
: Mortality, fecundity and the `density_dependent` switch.

`grid`
: The age grid.

`steps`
: Number of steps; the result has `steps + 1` time slices.

## Returns

A `Series` of shape `[..., steps + 1, A]`.

## Errors

None are raised.

## Practical Examples

### Example 1

The total population at every tenth step: it follows `exp(r t)` from the stable density.

<!-- example: natsci/reference/age_structured/trajectory_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  const auto n0 = ages.mul(-0.5).exp();  // the stable age density for r = 0.3, mu = 0.2
  const auto path = age::trajectory(n0, model, grid, 50);
  const auto totals = age::total(path, grid);
  out.writeln("shape =", path.sizes());
  out.writeln("total / total(0) =", totals.slice(0, 0, 51, 10).div(totals.select(0, 0)).items<double>());
  out.writeln("exp(0.3 t)       =", pluss::series::arange(0.0, 51.0, 10.0, pluss::ScalarType::Float64).mul(0.1 * 0.3).exp().items<double>());
}
```

Output

```text
shape = [51, 200]
total / total(0) = [1.00000, 1.34998, 1.82245, 2.46027, 3.32133, 4.48373]
exp(0.3 t)       = [1.00000, 1.34986, 1.82212, 2.45960, 3.32012, 4.48169]
```
<!-- /example -->

### Example 2

The age structure over time: the share of newborns (age below 1) in a population started with only newborns settles at the stable value.

<!-- example: natsci/reference/age_structured/trajectory_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  const auto n0 = ages.lt(1.0).to(pluss::ScalarType::Float64);
  const auto path = age::trajectory(n0, model, grid, 200);
  const auto young = age::total(path.slice(1, 0, 11, 1), age::Grid{.step = 0.1, .nodes = 11});
  out.writeln("share below age 1 at t = 0, 5, 10, 15, 20 =", young.div(age::total(path, grid)).slice(0, 0, 201, 50).items<double>());
  out.writeln("stable share =", 1.0 - std::exp(-0.5));
}
```

Output

```text
share below age 1 at t = 0, 5, 10, 15, 20 = [1.0000, 0.3935, 0.3935, 0.3935, 0.3935]
stable share = 0.3935
```
<!-- /example -->

### Example 3

A zero-step trajectory holds only the starting density.

<!-- example: natsci/reference/age_structured/trajectory_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  const auto n0 = ages.mul(-0.5).exp();  // the stable age density for r = 0.3, mu = 0.2
  const auto path = age::trajectory(n0, model, grid, 0);
  out.writeln("shape =", path.sizes());
}
```

Output

```text
shape = [1, 200]
```
<!-- /example -->

## See Also

- [`age::simulate`](simulate.md) returns only the last density.
- [`age::total`](total.md) reduces each slice to a population size.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="simulate.html">
    <span class="label">Previous</span>
    <span class="title">simulate</span>
  </a>
  <a class="next-link" href="euler_lotka.html">
    <span class="label">Next</span>
    <span class="title">euler_lotka</span>
  </a>
</div>
<!-- apiref:nav:end -->
