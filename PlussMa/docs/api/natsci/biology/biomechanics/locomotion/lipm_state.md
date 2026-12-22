# `loc::lipm_state`

[Back to Legged locomotion](../locomotion.md)

The closed-form position and velocity of the linear inverted pendulum after a time.

## Signature

```cpp
loc::Lipm loc::lipm_state(
    const pluss::Series& x0,
    const pluss::Series& v0,
    const pluss::Series& t,
    const pluss::Series& tc);
```

## What It Does

Walking is modelled as a point mass at constant height `z0` over a point foot, `x'' = (g / z0) x`, with time constant `Tc = sqrt(z0 / g)`. The solution is exact:

```{math}
x(t) = x_0 \cosh(t / T_c) + T_c v_0 \sinh(t / T_c), \qquad v(t) = \frac{x_0}{T_c} \sinh(t / T_c) + v_0 \cosh(t / T_c).
```

The position is measured from the foot. The quantity `v^2 - x^2 / Tc^2` is conserved, and the pendulum falls away from the foot unless `x_0 + Tc v_0 = 0` (see [`loc::lipm_capture_point`](lipm_capture_point.md)).

## Parameters

`x0`, `v0`
: Initial position of the mass relative to the foot, and velocity, any shape.

`t`
: Elapsed time, broadcast with the others.

`tc`
: Time constant `sqrt(z0 / g)`, a taller pendulum is slower.

## Returns

`loc::Lipm` with fields `x` and `v`, `Series` shaped like the broadcast arguments.

## Errors

None are raised.

## Practical Examples

### Example 1

A mass 5 cm behind the foot, moving forward at 0.4 m/s, at a few times: the state against the closed form, and the conserved orbital energy.

<!-- example: natsci/reference/locomotion/lipm_state_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto x0 = pluss::make_series({-0.05}), v0 = pluss::make_series({0.4});
  const auto times = pluss::make_series({0.0, 0.2, 0.4, 0.6});
  const auto s = loc::lipm_state(x0.expand({4}), v0.expand({4}), times, tc.expand({4}));
  out.writeln("t  =", times.items<double>());
  out.writeln("x  =", s.x.items<double>());
  out.writeln("v  =", s.v.items<double>());
  out.writeln("v^2 - x^2/tc^2 =", s.v.square().sub(s.x.div(tc).square()).items<double>());
}
```

Output

```text
t  = [0.000000, 0.200000, 0.400000, 0.600000]
x  = [-0.050000, 0.024641, 0.110419, 0.246096]
v  = [0.400000, 0.373330, 0.515374, 0.890321]
v^2 - x^2/tc^2 = [0.132759, 0.132759, 0.132759, 0.132759]
```
<!-- /example -->

### Example 2

Starting on the capture point `x0 = -Tc v0` the mass comes to rest over the foot: `x(t) = x0 exp(-t / Tc)`.

<!-- example: natsci/reference/locomotion/lipm_state_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const auto tc = pluss::make_series({std::sqrt(0.9 / 9.80665)}); // CoM height 0.9 m
  const auto v0 = pluss::make_series({0.5});
  const auto x0 = tc.mul(v0).neg();
  const auto times = pluss::make_series({0.1, 0.5, 1.5, 3.0});
  const auto s = loc::lipm_state(x0.expand({4}), v0.expand({4}), times, tc.expand({4}));
  out.writeln("x  =", s.x.items<double>());
  out.writeln("closed form =", x0.expand({4}).mul(times.div(tc).neg().exp()).items<double>());
}
```

Output

```text
x  = [-1.089e-01, -2.908e-02, -1.071e-03, -7.578e-06]
closed form = [-1.089e-01, -2.908e-02, -1.071e-03, -7.578e-06]
```
<!-- /example -->

### Example 3

Lanes: three pendulum heights at the same state. A taller pendulum has a larger time constant and falls away more slowly.

<!-- example: natsci/reference/locomotion/lipm_state_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto z0 = pluss::make_series({0.6, 0.9, 1.2});
  const auto tc = z0.div(9.80665).sqrt();
  const auto one = z0.mul(0.0);
  const auto s = loc::lipm_state(one.add(0.05), one.add(0.2), one.add(0.5), tc);
  out.writeln("time constant =", tc.items<double>());
  out.writeln("x after 0.5 s =", s.x.items<double>());
}
```

Output

```text
time constant = [0.2474, 0.3029, 0.3498]
x after 0.5 s = [0.3755, 0.2870, 0.2481]
```
<!-- /example -->

## See Also

- [`loc::lipm_capture_point`](lipm_capture_point.md) and [`loc::lipm_time_to_position`](lipm_time_to_position.md) are the other closed forms.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slip_apex_map.html">
    <span class="label">Previous</span>
    <span class="title">slip_apex_map</span>
  </a>
  <a class="next-link" href="lipm_capture_point.html">
    <span class="label">Next</span>
    <span class="title">lipm_capture_point</span>
  </a>
</div>
<!-- apiref:nav:end -->
