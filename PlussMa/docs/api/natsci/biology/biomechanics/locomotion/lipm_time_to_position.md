# `loc::lipm_time_to_position`

[Back to Legged locomotion](../locomotion.md)

The time at which the inverted pendulum first reaches a position.

## Signature

```cpp
pluss::Series loc::lipm_time_to_position(
    const pluss::Series& x0,
    const pluss::Series& v0,
    const pluss::Series& x1,
    const pluss::Series& tc);
```

## What It Does

Solves `x(t) = x1` in closed form. With `u = exp(t / Tc)` the equation is quadratic, `A u^2 - x1 u + B = 0`, where `A = (x0 + Tc v0) / 2` and `B = (x0 - Tc v0) / 2`; the earliest root with `u >= 1` gives the time. When the pendulum never reaches the position, for example when it is heading away or turns back before reaching it, the result is NaN. Use it to time a foot placement or a step.

## Parameters

`x0`, `v0`
: Initial position and velocity relative to the foot.

`x1`
: Target position.

`tc`
: Time constant `sqrt(z0 / g)`.

## Returns

A `Series` of times in seconds, NaN where the position is never reached.

## Errors

None are raised.

## Practical Examples

### Example 1

The time to move from `x = -0.1` at 0.5 m/s to `x = 0.2`, checked by evaluating the state at that time.

<!-- example: natsci/reference/locomotion/lipm_time_to_position_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto x0 = pluss::make_series({-0.1}), v0 = pluss::make_series({0.5}), x1 = pluss::make_series({0.2});
  const auto t = loc::lipm_time_to_position(x0, v0, x1, tc);
  out.writeln("time =", t.items<double>(), " position then =", loc::lipm_state(x0, v0, t, tc).x.items<double>());
}
```

Output

```text
time = [0.643141]  position then = [0.200000]
```
<!-- /example -->

### Example 2

A position the pendulum never reaches: moving away from the foot it cannot get back, and a mass falling backwards cannot reach a point ahead. Both are NaN, next to a position that is reached.

<!-- example: natsci/reference/locomotion/lipm_time_to_position_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto x0 = pluss::make_series({0.1, 0.1, -0.1});
  const auto v0 = pluss::make_series({0.5, 0.5, -0.4});
  const auto x1 = pluss::make_series({0.4, -0.2, 0.2});
  out.writeln("times =", loc::lipm_time_to_position(x0, v0, x1.expand({3}), tc.expand({3})).items<double>());
}
```

Output

```text
times = [0.356539, nan, nan]
```
<!-- /example -->

### Example 3

Lanes: times to a target step at three speeds. A faster mass arrives sooner.

<!-- example: natsci/reference/locomotion/lipm_time_to_position_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto v0 = pluss::make_series({0.3, 0.6, 1.2});
  out.writeln("speeds =", v0.items<double>());
  out.writeln("times to x = 0.3 =", loc::lipm_time_to_position(v0.mul(0.0), v0, v0.mul(0.0).add(0.3), tc.expand({3})).items<double>());
}
```

Output

```text
speeds = [0.3000, 0.6000, 1.2000]
times to x = 0.3 = [0.5785, 0.3864, 0.2279]
```
<!-- /example -->

## See Also

- [`loc::lipm_state`](lipm_state.md) evaluates the state at a time.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lipm_capture_point.html">
    <span class="label">Previous</span>
    <span class="title">lipm_capture_point</span>
  </a>
</div>
<!-- apiref:nav:end -->
