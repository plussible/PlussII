# `mus::passive_force_length`

[Back to Hill-type muscle](../muscle.md)

The closed-form passive force of a stretched muscle fibre.

## Signature

```cpp
pluss::Series mus::passive_force_length(
    const pluss::Series& norm_fiber_length,
    const Coeff& strain_at_one = 0.6);
```

## What It Does

The force that stretching a relaxed fibre produces, in units of the maximum isometric force: an exponential in the strain `l - 1`, offset so that it is very small at short lengths, and scaled so that it equals exactly 1 at the strain `strain_at_one`. A stiffer muscle has a smaller `strain_at_one`. [`ml::passive_force_length`](../millard/passive_force_length.md) is the smooth Bezier alternative.

## Parameters

`norm_fiber_length`
: Fibre length divided by optimal fibre length, any shape.

`strain_at_one`
: The strain `l - 1` at which the passive force reaches the maximum isometric force. Lowering it makes the muscle stiffer.

## Returns

A `Series` shaped like `norm_fiber_length`.

## Errors

None are raised.

## Practical Examples

### Example 1

The default curve (strain 0.6 at unit force): exactly 1 at `l = 1.6` and small below the optimum.

<!-- example: natsci/reference/muscle/passive_force_length_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto l = pluss::make_series({0.8, 1.0, 1.3, 1.6});
  out.writeln("length  =", l.items<double>());
  out.writeln("passive =", mus::passive_force_length(l).items<double>());
}
```

Output

```text
length  = [0.800000, 1.000000, 1.300000, 1.600000]
passive = [0.004740, 0.018229, 0.135259, 1.000000]
```
<!-- /example -->

### Example 2

A stiffer fibre: with `strain_at_one = 0.4` the force is 1 at `l = 1.4`.

<!-- example: natsci/reference/muscle/passive_force_length_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto l = pluss::make_series({1.2, 1.4, 1.6});
  out.writeln("default =", mus::passive_force_length(l).items<double>());
  out.writeln("stiffer =", mus::passive_force_length(l, 0.4).items<double>());
}
```

Output

```text
default = [0.069401, 0.263532, 1.000000]
stiffer = [0.135330, 1.000000, 7.389095]
```
<!-- /example -->

### Example 3

Lanes: three strains at one unit-force strain per lane, at the same length 1.5.

<!-- example: natsci/reference/muscle/passive_force_length_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto l = pluss::make_series({1.5, 1.5, 1.5});
  out.writeln("force =", mus::passive_force_length(l, pluss::make_series({0.4, 0.5, 0.6})).items<double>());
}
```

Output

```text
force = [2.7183, 1.0000, 0.5134]
```
<!-- /example -->

## See Also

- [`mus::active_force_length`](active_force_length.md) is the active counterpart.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="active_force_length.html">
    <span class="label">Previous</span>
    <span class="title">active_force_length</span>
  </a>
  <a class="next-link" href="force_velocity.html">
    <span class="label">Next</span>
    <span class="title">force_velocity</span>
  </a>
</div>
<!-- apiref:nav:end -->
