# `mus::force_velocity`

[Back to Hill-type muscle](../muscle.md)

The closed-form force-velocity multiplier of a muscle fibre.

## Signature

```cpp
pluss::Series mus::force_velocity(
    const pluss::Series& norm_fiber_velocity);
```

## What It Does

The factor by which fibre velocity changes the active force: below 1 while shortening (negative velocity), 1 near isometric, above 1 while lengthening. The velocity is normalised by the maximum shortening speed, so `v = -1` is the fastest shortening and the force there is 0 (a shortening faster than that gives no force, never a negative one). [`ml::force_velocity`](../millard/force_velocity.md) is the smooth Bezier alternative.

## Parameters

`norm_fiber_velocity`
: Fibre velocity divided by the maximum contraction velocity, any shape, in `[-1, 1]`; shortening is negative.

## Returns

A `Series` shaped like the argument, never negative.

## Errors

None are raised.

## Practical Examples

### Example 1

The curve at five velocities: 0 at the maximum shortening speed, near 1 at rest, larger while lengthening.

<!-- example: natsci/reference/muscle/force_velocity_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto v = pluss::make_series({-1.0, -0.5, 0.0, 0.5, 1.0});
  out.writeln("velocity =", v.items<double>());
  out.writeln("factor   =", mus::force_velocity(v).items<double>());
}
```

Output

```text
velocity = [-1.0000, -0.5000, 0.0000, 0.5000, 1.0000]
factor   = [0.0000, 0.2340, 1.0000, 1.5884, 1.7943]
```
<!-- /example -->

### Example 2

The curve increases with velocity: a fine grid and the check that every step is nondecreasing.

<!-- example: natsci/reference/muscle/force_velocity_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto v = pluss::series::linspace(-1.0, 1.0, 41, pluss::ScalarType::Float64);
  const auto f = mus::force_velocity(v);
  out.writeln("nondecreasing =", f.diff(1).ge(0.0).all().item<bool>(), " range =", f.amin().item<double>(), "to", f.amax().item<double>());
}
```

Output

```text
nondecreasing = true  range = 0.0000 to 1.7943
```
<!-- /example -->

### Example 3

Faster than the maximum shortening speed there is no force, and the curve stays at 0.

<!-- example: natsci/reference/muscle/force_velocity_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  out.writeln(mus::force_velocity(pluss::make_series({-1.5, -1.2, -1.0})).items<double>());
}
```

Output

```text
[0.0000, 0.0000, 0.0000]
```
<!-- /example -->

## See Also

- [`mus::active_force_length`](active_force_length.md) is the length factor.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="passive_force_length.html">
    <span class="label">Previous</span>
    <span class="title">passive_force_length</span>
  </a>
  <a class="next-link" href="tendon_force_length.html">
    <span class="label">Next</span>
    <span class="title">tendon_force_length</span>
  </a>
</div>
<!-- apiref:nav:end -->
