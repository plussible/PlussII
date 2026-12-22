# `mus::active_force_length`

[Back to Hill-type muscle](../muscle.md)

The closed-form active force-length multiplier of a muscle fibre.

## Signature

```cpp
pluss::Series mus::active_force_length(
    const pluss::Series& norm_fiber_length,
    const Coeff& width_scale = 1.0);
```

## What It Does

How much of its maximum force a fibre can produce at normalised length `l` (length over optimal length): a sum of three Gaussian-like terms, peaking near 1 at the optimal length and falling to near zero for short and long fibres. `width_scale` stretches the horizontal axis about `l = 1`, so a muscle with a wider working range has `width_scale > 1`. It is elementwise on any shape. [`ml::active_force_length`](../millard/active_force_length.md) is the smooth Bezier alternative.

## Parameters

`norm_fiber_length`
: Fibre length divided by optimal fibre length, any shape.

`width_scale`
: Horizontal scale of the curve. At 2 the curve at `l` equals the unscaled curve at `1 + (l - 1) / 2`.

## Returns

A `Series` shaped like `norm_fiber_length`.

## Errors

None are raised.

## Practical Examples

### Example 1

The curve at five lengths: about 1 at the optimum and little at the ends of the range.

<!-- example: natsci/reference/muscle/active_force_length_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto l = pluss::make_series({0.4, 0.7, 1.0, 1.3, 1.7});
  out.writeln("length =", l.items<double>());
  out.writeln("active =", mus::active_force_length(l).items<double>());
}
```

Output

```text
length = [0.4000, 0.7000, 1.0000, 1.3000, 1.7000]
active = [0.0255, 0.6842, 1.0000, 0.5812, 0.0640]
```
<!-- /example -->

### Example 2

The width scale: with `width_scale = 2` the value at `l = 1.5` equals the unscaled value at `l = 1.25`.

<!-- example: natsci/reference/muscle/active_force_length_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  out.writeln("scaled   =", mus::active_force_length(pluss::make_series({1.5}), 2.0).items<double>());
  out.writeln("unscaled =", mus::active_force_length(pluss::make_series({1.25})).items<double>());
}
```

Output

```text
scaled   = [0.68955347]
unscaled = [0.68955347]
```
<!-- /example -->

### Example 3

Lanes: a width scale per lane, here three muscles at the same length 1.4.

<!-- example: natsci/reference/muscle/active_force_length_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto l = pluss::make_series({1.4, 1.4, 1.4});
  out.writeln("width scale 0.8, 1, 1.5 =", mus::active_force_length(l, pluss::make_series({0.8, 1.0, 1.5})).items<double>());
}
```

Output

```text
width scale 0.8, 1, 1.5 = [0.2261, 0.3802, 0.6535]
```
<!-- /example -->

## See Also

- [`mus::force_velocity`](force_velocity.md) and [`mus::passive_force_length`](passive_force_length.md) are the other fibre curves.
- [`mus::isometric_equilibrium`](isometric_equilibrium.md) uses all of them.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="passive_force_length.html">
    <span class="label">Next</span>
    <span class="title">passive_force_length</span>
  </a>
</div>
<!-- apiref:nav:end -->
