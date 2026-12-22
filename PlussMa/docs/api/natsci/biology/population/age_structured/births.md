# `age::births`

[Back to Age-structured populations](../age_structured.md)

The birth rate, the integral of fecundity times density over age.

## Signature

```cpp
pluss::Series age::births(
    const pluss::Series& n,
    const pluss::Series& beta,
    const age::Grid& grid);
```

## What It Does

Computes `B = integral beta(a) n(a) da` by the trapezoid rule on the grid nodes: the rate at which newborns enter the population. Together with [`age::total`](total.md) it gives the per-capita birth rate `B / N`.

## Parameters

`n`
: Age density `[..., A]`.

`beta`
: Fecundity at the age nodes `[A]` or `[..., A]`. Raising it raises the births in proportion.

`grid`
: The age grid.

## Returns

A `Series` of shape `[...]`.

## Errors

None are raised.

## Practical Examples

### Example 1

Constant fecundity 0.5 on the density `exp(-a)`: births are half the total.

<!-- example: natsci/reference/age_structured/births_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto n = ages.neg().exp();
  out.writeln("births =", age::births(n, ages.mul(0.0).add(0.5), grid).item<double>());
}
```

Output

```text
births = 0.500417
```
<!-- /example -->

### Example 2

Fecundity that starts at age 2 gives fewer births: here 0.5 for ages 2 and above, with exact value `0.5 exp(-2)`. The jump falls on a node, so the trapezoid rule is only first-order accurate here and the result differs by about `h / 2` times the jump.

<!-- example: natsci/reference/age_structured/births_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto n = ages.neg().exp();
  const auto beta = ages.ge(2.0).to(pluss::ScalarType::Float64).mul(0.5);
  out.writeln("births =", age::births(n, beta, grid).item<double>(), " exact", 0.5 * std::exp(-2.0));
}
```

Output

```text
births = 0.071107  exact 0.067668
```
<!-- /example -->

### Example 3

Three fecundity levels as lanes: the births scale with the level.

<!-- example: natsci/reference/age_structured/births_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto n = ages.neg().exp();
  const auto level = pluss::make_series({0.25, 0.5, 1.0}).reshape({3, 1});
  out.writeln("births =", age::births(n, ages.mul(0.0).add(1.0).mul(level), grid).items<double>());
}
```

Output

```text
births = [0.250208, 0.500417, 1.000833]
```
<!-- /example -->

## See Also

- [`age::total`](total.md) is the population total.
- [`age::step`](step.md) uses the same integral to fill the newborn node.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="total.html">
    <span class="label">Previous</span>
    <span class="title">total</span>
  </a>
  <a class="next-link" href="survivorship.html">
    <span class="label">Next</span>
    <span class="title">survivorship</span>
  </a>
</div>
<!-- apiref:nav:end -->
