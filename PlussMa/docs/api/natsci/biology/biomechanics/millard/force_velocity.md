# `ml::force_velocity`

[Back to Smooth muscle curves](../millard.md)

The smooth force-velocity curve of a muscle fibre.

## Signature

```cpp
bz::Curve ml::force_velocity(
    const ml::VelocityParams& q = {});
```

## What It Does

The multiplier on the active force as a function of the normalised fibre velocity `v` (shortening negative, from -1 at the maximum shortening speed to +1 at the maximum lengthening speed). It is 0 at `v = -1`, 1 at `v = 0` with slope `isometric_slope`, and `max_eccentric_multiplier` at `v = 1`. Four quintic Bezier pieces join with continuous slope and curvature. The result is a curve value.

`ml::VelocityParams` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `max_eccentric_multiplier` | `double` | 1.4 | Force multiplier at the maximum lengthening speed. Raise it for muscle that resists stretch more. |
| `concentric_slope_at_vmax` | `double` | 0 | Slope at the maximum shortening speed. |
| `concentric_slope_near_vmax` | `double` | 0.25 | Slope of the curve just before it, which sets how sharply force falls to zero. |
| `isometric_slope` | `double` | 5 | Slope at zero velocity: how quickly force changes when the speed changes from isometric. |
| `eccentric_slope_at_vmax` | `double` | 0 | Slope at the maximum lengthening speed. |
| `eccentric_slope_near_vmax` | `double` | 0.15 | Slope just before it. |
| `concentric_curviness`, `eccentric_curviness` | `double` | 0.6, 0.9 | Corner rounding of the shortening and lengthening sides, 0 to 1. |

## Parameters

`q`
: The shape parameters, see above.

## Returns

`bz::Curve` (`pluss::subsp::math::bezier::Curve`) with fields `segments` (the smooth pieces), `slope_below` and `slope_above` (the straight-line slopes continued beyond the two ends). Evaluate it with `bz::value(curve, x)`, `bz::evaluate(curve, x)` (value, slope and curvature) and `bz::inverse(curve, y)`.

## Errors

None are raised.

## Practical Examples

### Example 1

The default curve at its key points: 0 at the maximum shortening speed, 1 isometric with slope 5, and 1.4 at the maximum lengthening speed.

<!-- example: natsci/reference/millard/force_velocity_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::force_velocity();
  const auto v = pluss::make_series({-1.0, -0.5, 0.0, 0.5, 1.0});
  out.writeln("velocity =", v.items<double>());
  out.writeln("force    =", bz::value(curve, v).items<double>());
  out.writeln("slope at 0 =", bz::evaluate(curve, pluss::make_series({0.0})).slope.items<double>());
}
```

Output

```text
velocity = [-1.0000, -0.5000, 0.0000, 0.5000, 1.0000]
force    = [0.0000, 0.1581, 1.0000, 1.3311, 1.4000]
slope at 0 = [5.0000]
```
<!-- /example -->

### Example 2

A stronger eccentric response: `max_eccentric_multiplier = 1.8` raises the lengthening side and leaves the shortening side alone.

<!-- example: natsci/reference/millard/force_velocity_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto v = pluss::make_series({-0.8, -0.3, 0.0, 0.4, 1.0});
  out.writeln("velocity =", v.items<double>());
  out.writeln("default  =", bz::value(ml::force_velocity(), v).items<double>());
  out.writeln("stronger =", bz::value(ml::force_velocity({.max_eccentric_multiplier = 1.8}), v).items<double>());
}
```

Output

```text
velocity = [-0.8000, -0.3000, 0.0000, 0.4000, 1.0000]
default  = [0.0379, 0.3302, 1.0000, 1.3141, 1.4000]
stronger = [0.0379, 0.3302, 1.0000, 1.7041, 1.8000]
```
<!-- /example -->

### Example 3

Monotonic and invertible: the curve increases with velocity, so a force multiplier gives back its velocity through the inverse.

<!-- example: natsci/reference/millard/force_velocity_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::force_velocity({.isometric_slope = 3.0, .concentric_curviness = 0.3});
  const auto v = pluss::series::linspace(-0.95, 0.95, 7, pluss::ScalarType::Float64);
  const auto f = bz::value(curve, v);
  out.writeln("increasing =", f.diff(1).gt(0.0).all().item<bool>());
  out.writeln("largest inverse error =", bz::inverse(curve, f).sub(v).abs().amax().item<double>());
}
```

Output

```text
increasing = true
largest inverse error = 9.99e-16
```
<!-- /example -->

## See Also

- [`ml::curves`](curves.md) uses it, together with its inverse.
- [`muscle::force_velocity`](../muscle/force_velocity.md) is the closed-form alternative.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="active_force_length.html">
    <span class="label">Previous</span>
    <span class="title">active_force_length</span>
  </a>
  <a class="next-link" href="passive_force_length.html">
    <span class="label">Next</span>
    <span class="title">passive_force_length</span>
  </a>
</div>
<!-- apiref:nav:end -->
