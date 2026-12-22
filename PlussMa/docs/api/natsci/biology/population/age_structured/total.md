# `age::total`

[Back to Age-structured populations](../age_structured.md)

The total population, the integral of the age density.

## Signature

```cpp
pluss::Series age::total(
    const pluss::Series& n,
    const age::Grid& grid);
```

## What It Does

Integrates the age density over age by the trapezoid rule on the grid nodes: `N = integral n(a) da`. Leading axes are independent lanes. Use it to read the population size from a density returned by [`age::simulate`](simulate.md).

## Parameters

`n`
: Age density `[..., A]`, one value per age node.

`grid`
: The age grid, see [`age::step`](step.md). Its `step` is the quadrature weight.

## Returns

A `Series` of shape `[...]`.

## Errors

None are raised.

## Practical Examples

### Example 1

The density `exp(-a)` integrates to 1 up to the quadrature error of about `h^2 / 12 = 8e-4` at this step and the tail beyond age 19.9.

<!-- example: natsci/reference/age_structured/total_1.cpp -->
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
  out.writeln("total =", age::total(ages.neg().exp(), grid).item<double>());
}
```

Output

```text
total = 1.00083319
```
<!-- /example -->

### Example 2

Two densities at once: the second is twice the first.

<!-- example: natsci/reference/age_structured/total_2.cpp -->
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
  const auto n = pluss::series::pile({ages.neg().exp(), ages.neg().exp().mul(2.0)}, 0);
  out.writeln("shape =", n.sizes());
  out.writeln("totals =", age::total(n, grid).items<double>());
}
```

Output

```text
shape = [2, 200]
totals = [1.000833, 2.001666]
```
<!-- /example -->

### Example 3

The trapezoid rule converges at second order: halving the step cuts the error in `integral exp(-a) da` over `[0, 3]` by about four.

<!-- example: natsci/reference/age_structured/total_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  for (double h : {0.2, 0.1, 0.05}) {
    const age::Grid grid{.step = h, .nodes = static_cast<std::int64_t>(std::round(3.0 / h)) + 1};
    out.writeln("step =", h, " error =", age::total(grid.ages().neg().exp(), grid).item<double>() - (1.0 - std::exp(-3.0)));
  }
}
```

Output

```text
step = 2.000e-01  error = 3.165e-03
step = 1.000e-01  error = 7.917e-04
step = 5.000e-02  error = 1.980e-04
```
<!-- /example -->

## See Also

- [`age::births`](births.md) weights the density with a fecundity.
- [`age::simulate`](simulate.md) produces densities.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="births.html">
    <span class="label">Next</span>
    <span class="title">births</span>
  </a>
</div>
<!-- apiref:nav:end -->
