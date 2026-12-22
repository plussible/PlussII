# `loc::lipm_capture_point`

[Back to Legged locomotion](../locomotion.md)

The foot position that brings the inverted pendulum to rest over the foot.

## Signature

```cpp
pluss::Series loc::lipm_capture_point(
    const pluss::Series& x,
    const pluss::Series& v,
    const pluss::Series& tc);
```

## What It Does

The capture point (extrapolated centre of mass) is `x + Tc v`. Placing the foot there makes the position relative to the foot satisfy `x + Tc v = 0`, and the pendulum then settles over the foot without falling. A step shorter than the capture point leaves the body falling forward; a longer one makes it fall backwards.

## Parameters

`x`, `v`
: Position and velocity of the mass along the direction of travel.

`tc`
: Time constant `sqrt(z0 / g)`.

## Returns

A `Series` of capture-point positions in the frame of `x`.

## Errors

None are raised.

## Practical Examples

### Example 1

A mass at 0.1 m moving at 0.5 m/s with a time constant of 0.3 s has its capture point 0.15 m beyond it.

<!-- example: natsci/reference/locomotion/lipm_capture_point_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  out.writeln("capture point =", loc::lipm_capture_point(pluss::make_series({0.1}), pluss::make_series({0.5}), pluss::make_series({0.3})).items<double>());
}
```

Output

```text
capture point = [0.2500]
```
<!-- /example -->

### Example 2

Placing the foot at the capture point: measured from that foot, `x + Tc v` is zero at the start and stays zero as the state is propagated, so the mass settles over the foot.

<!-- example: natsci/reference/locomotion/lipm_capture_point_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto x0 = pluss::make_series({0.0}), v0 = pluss::make_series({0.6});
  const auto foot = loc::lipm_capture_point(x0, v0, tc);
  const auto times = pluss::make_series({0.2, 0.6, 1.0});
  const auto s = loc::lipm_state(x0.sub(foot).expand({3}), v0.expand({3}), times, tc.expand({3}));
  out.writeln("foot at", foot.items<double>());
  out.writeln("capture point relative to the foot =", loc::lipm_capture_point(s.x, s.v, tc.expand({3})).items<double>());
}
```

Output

```text
foot at [1.82e-01]
capture point relative to the foot = [1.39e-17, 4.86e-17, -1.72e-16]
```
<!-- /example -->

### Example 3

Lanes: capture points for three speeds, from a mass directly over the foot.

<!-- example: natsci/reference/locomotion/lipm_capture_point_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto v = pluss::make_series({0.3, 0.8, 1.4});
  out.writeln("speeds         =", v.items<double>());
  out.writeln("capture points =", loc::lipm_capture_point(v.mul(0.0), v, tc.expand({3})).items<double>());
}
```

Output

```text
speeds         = [0.3000, 0.8000, 1.4000]
capture points = [0.0909, 0.2424, 0.4241]
```
<!-- /example -->

## See Also

- [`loc::lipm_state`](lipm_state.md) evolves the state.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lipm_state.html">
    <span class="label">Previous</span>
    <span class="title">lipm_state</span>
  </a>
  <a class="next-link" href="lipm_time_to_position.html">
    <span class="label">Next</span>
    <span class="title">lipm_time_to_position</span>
  </a>
</div>
<!-- apiref:nav:end -->
