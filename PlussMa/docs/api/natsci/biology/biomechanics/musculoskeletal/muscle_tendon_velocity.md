# `ms::muscle_tendon_velocity`

[Back to Muscle-driven limbs](../musculoskeletal.md)

The lengthening speed of every muscle-tendon unit.

## Signature

```cpp
pluss::Series ms::muscle_tendon_velocity(
    const ms::Moments& m,
    const pluss::Series& q,
    const pluss::Series& qd);
```

## What It Does

The time derivative of the muscle-tendon length, `dL_i / dt = - sum_j r_ij qd_j`: positive when the muscle is lengthening. It is what the muscle simulation takes as its velocity input.

## Parameters

`m`
: The moment description.

`q`, `qd`
: Joint angles and velocities `[..., J]`.

## Returns

A `Series` `[..., M]` in m/s.

## Errors

None are raised.

## Practical Examples

### Example 1

A flexing elbow at 2 rad/s: the flexor shortens at `0.04 * 2` and the extensor lengthens at `0.03 * 2`.

<!-- example: natsci/reference/musculoskeletal/muscle_tendon_velocity_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // an elbow: a flexor (moment arm +0.04 m) and an extensor (-0.03 m), both 0.3 m long at 0.5 rad
  const auto moments = ms::constant_arms(pluss::make_series({0.04, -0.03}).reshape({2, 1}), pluss::make_series({0.3, 0.3}), pluss::make_series({0.5}));
  out.writeln("velocities =", ms::muscle_tendon_velocity(moments, pluss::make_series({0.5}), pluss::make_series({2.0})).items<double>());
}
```

Output

```text
velocities = [-0.0800, 0.0600]
```
<!-- /example -->

### Example 2

The numerical derivative of the length agrees: a central difference of `muscle_tendon_length` along a motion `q(t) = 0.5 + 0.8 sin(t)`, with a varying arm.

<!-- example: natsci/reference/musculoskeletal/muscle_tendon_velocity_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const ms::Moments moments{.coefficients = pluss::make_series({0.03, 0.04, -0.04}).reshape({1, 1, 3}), .reference_length = pluss::make_series({0.3}), .reference_angle = pluss::make_series({0.0})};
  const double t = 0.7, h = 1e-5;
  const auto q = [&](double s) { return pluss::make_series({0.5 + 0.8 * std::sin(s)}); };
  const auto qd = pluss::make_series({0.8 * std::cos(t)});
  const auto analytic = ms::muscle_tendon_velocity(moments, q(t), qd);
  const auto numeric = ms::muscle_tendon_length(moments, q(t + h)).sub(ms::muscle_tendon_length(moments, q(t - h))).div(2.0 * h);
  out.writeln("difference =", analytic.sub(numeric).abs().items<double>());
}
```

Output

```text
difference = [3.63e-13]
```
<!-- /example -->

### Example 3

Lanes: velocities at five time samples of a swing.

<!-- example: natsci/reference/musculoskeletal/muscle_tendon_velocity_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // an elbow: a flexor (moment arm +0.04 m) and an extensor (-0.03 m), both 0.3 m long at 0.5 rad
  const auto moments = ms::constant_arms(pluss::make_series({0.04, -0.03}).reshape({2, 1}), pluss::make_series({0.3, 0.3}), pluss::make_series({0.5}));
  const auto qd = pluss::make_series({-2.0, -1.0, 0.5, 1.0, 2.0}).unsqueeze(-1);
  const auto v = ms::muscle_tendon_velocity(moments, qd.mul(0.0).add(0.5), qd);
  out.writeln("joint velocity =", qd.reshape({5}).items<double>());
  out.writeln("flexor velocity =", v.select(1, 0).items<double>());
}
```

Output

```text
joint velocity = [-2.0000, -1.0000, 0.5000, 1.0000, 2.0000]
flexor velocity = [0.0800, 0.0400, -0.0200, -0.0400, -0.0800]
```
<!-- /example -->

## See Also

- [`ms::muscle_tendon_length`](muscle_tendon_length.md) is the length itself.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="muscle_tendon_length.html">
    <span class="label">Previous</span>
    <span class="title">muscle_tendon_length</span>
  </a>
  <a class="next-link" href="joint_torques.html">
    <span class="label">Next</span>
    <span class="title">joint_torques</span>
  </a>
</div>
<!-- apiref:nav:end -->
