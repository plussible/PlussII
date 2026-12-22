# `age::survivorship`

[Back to Age-structured populations](../age_structured.md)

The probability of surviving to each age node, `exp(-integral mu da)`.

## Signature

```cpp
pluss::Series age::survivorship(
    const pluss::Series& mortality_at_nodes,
    const age::Grid& grid);
```

## What It Does

Integrates the mortality rate along age by the cumulative trapezoid rule and exponentiates: `l(a) = exp(-integral_0^a mu(s) ds)`. Node 0 has survivorship 1. The result feeds [`age::euler_lotka`](euler_lotka.md) and shows the shape of the life table.

## Parameters

`mortality_at_nodes`
: Mortality rate at each node `[..., A]`. Raising it lowers survivorship.

`grid`
: The age grid.

## Returns

A `Series` of shape `[..., A]`.

## Errors

None are raised.

## Practical Examples

### Example 1

Constant mortality 0.2: `l(a) = exp(-0.2 a)`.

<!-- example: natsci/reference/age_structured/survivorship_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto l = age::survivorship(ages.mul(0.0).add(0.2), grid);
  const auto at = pluss::make_series({0.0, 10.0, 50.0, 100.0});
  out.writeln("l at nodes 0, 10, 50, 100 =", pluss::series::pile({l.select(0, 0), l.select(0, 10), l.select(0, 50), l.select(0, 100)}, 0).items<double>());
  out.writeln("exact                     =", at.mul(0.1 * -0.2).exp().items<double>());
}
```

Output

```text
l at nodes 0, 10, 50, 100 = [1.00000000, 0.81873075, 0.36787944, 0.13533528]
exact                     = [1.00000000, 0.81873075, 0.36787944, 0.13533528]
```
<!-- /example -->

### Example 2

Mortality that rises with age, `mu(a) = a`: `l(a) = exp(-a^2 / 2)`.

<!-- example: natsci/reference/age_structured/survivorship_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto l = age::survivorship(ages, grid);
  out.writeln("l at ages 1, 2, 3 =", pluss::series::pile({l.select(0, 10), l.select(0, 20), l.select(0, 30)}, 0).items<double>());
  out.writeln("exact             =", pluss::make_series({1.0, 2.0, 3.0}).square().mul(-0.5).exp().items<double>());
}
```

Output

```text
l at ages 1, 2, 3 = [0.60653066, 0.13533528, 0.01110900]
exact             = [0.60653066, 0.13533528, 0.01110900]
```
<!-- /example -->

### Example 3

Lanes: three mortality levels give three curves; the median age (where `l = 1/2`) is `ln 2 / mu` for each.

<!-- example: natsci/reference/age_structured/survivorship_3.cpp -->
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
  const auto mu = pluss::make_series({0.1, 0.2, 0.4});
  const auto l = age::survivorship(ages.mul(0.0).add(1.0).mul(mu.reshape({3, 1})), grid);
  const auto below = l.lt(0.5).to(pluss::ScalarType::Float64).sum(-1, false);
  out.writeln("mu            =", mu.items<double>());
  out.writeln("median age    =", l.ge(0.5).to(pluss::ScalarType::Float64).sum(-1, false).mul(grid.step).items<double>());
  out.writeln("ln 2 / mu     =", mu.reciprocal().mul(std::log(2.0)).items<double>());
}
```

Output

```text
mu            = [0.1000, 0.2000, 0.4000]
median age    = [7.0000, 3.5000, 1.8000]
ln 2 / mu     = [6.9315, 3.4657, 1.7329]
```
<!-- /example -->

## See Also

- [`age::euler_lotka`](euler_lotka.md) uses it with a fecundity.
- [`demography::life_table`](../demography/life_table.md) solves the same equation for discrete ages.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="births.html">
    <span class="label">Previous</span>
    <span class="title">births</span>
  </a>
  <a class="next-link" href="step.html">
    <span class="label">Next</span>
    <span class="title">step</span>
  </a>
</div>
<!-- apiref:nav:end -->
