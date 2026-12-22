# `ch::forward_dynamics`

[Back to Chain dynamics](../chain.md)

The joint accelerations produced by given torques.

## Signature

```cpp
pluss::Series ch::forward_dynamics(
    const ch::Chain& c,
    const pluss::Series& q,
    const pluss::Series& qd,
    const pluss::Series& tau,
    const pluss::Series& end_force = pluss::series::undefined());
```

## What It Does

Solves `M qdd = tau + J^T F - h` for the accelerations, where `h` is [`ch::bias_forces`](bias_forces.md), `M` the [`ch::mass_matrix`](mass_matrix.md) and `J^T F` the generalised torque of an end-point force. It is the right-hand side that [`ch::simulate`](simulate.md) integrates, and the exact inverse of [`ch::inverse_dynamics`](inverse_dynamics.md).

## Parameters

`c`
: The chain.

`q`, `qd`
: Joint angles and velocities `[..., n]`.

`tau`
: Actuator torques `[..., n]`.

`end_force`
: Optional force `(Fx, Fy)` `[..., 2]` on the distal end of the last link.

## Returns

A `Series` `[..., n]` of joint accelerations.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the arrays do not have one entry per joint.

## Practical Examples

### Example 1

A rod released from horizontal with no torque falls with `qdd = -m g c / (I + m c^2)`.

<!-- example: natsci/reference/chain/forward_dynamics_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // a uniform rod of 3 kg and 0.6 m: centre of mass at the middle, inertia m l^2 / 12 about it
  const auto mass = pluss::make_series({3.0}), length = pluss::make_series({0.6});
  const auto rod = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto zero = pluss::make_series({0.0});
  const auto acc = ch::forward_dynamics(rod, zero, zero, zero);
  out.writeln("qdd =", acc.items<double>(), " closed form", -3.0 * 9.80665 * 0.3 / (3.0 * 0.6 * 0.6 / 3.0));
}
```

Output

```text
qdd = [-24.516625]  closed form -24.516625
```
<!-- /example -->

### Example 2

Round trip with inverse dynamics: the torques of a prescribed motion give the accelerations back.

<!-- example: natsci/reference/chain/forward_dynamics_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto q = pluss::make_series({0.4, 0.8}), qd = pluss::make_series({1.0, -1.5}), qdd = pluss::make_series({3.0, -2.0});
  const auto tau = ch::inverse_dynamics(limb, q, qd, qdd);
  const auto back = ch::forward_dynamics(limb, q, qd, tau);
  out.writeln("torques       =", tau.items<double>());
  out.writeln("accelerations =", back.items<double>());
  out.writeln("largest difference =", back.sub(qdd).abs().amax().item<double>());
}
```

Output

```text
torques       = [1.46e+01, 1.57e+00]
accelerations = [3.00e+00, -2.00e+00]
largest difference = 2.13e-14
```
<!-- /example -->

### Example 3

An end force: the torques that hold a loaded limb still, with the load, give zero acceleration; without the load in the call the limb falls.

<!-- example: natsci/reference/chain/forward_dynamics_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto q = pluss::make_series({0.2, 0.5}), zero = pluss::make_series({0.0, 0.0}), load = pluss::make_series({0.0, -30.0});
  const auto hold = ch::inverse_dynamics(limb, q, zero, zero, load);
  out.writeln("with the load  =", ch::forward_dynamics(limb, q, zero, hold, load).items<double>());
  out.writeln("load forgotten =", ch::forward_dynamics(limb, q, zero, hold).items<double>());
}
```

Output

```text
with the load  = [0.000000, -0.000000]
load forgotten = [-1.234458, 117.992047]
```
<!-- /example -->

## See Also

- [`ch::inverse_dynamics`](inverse_dynamics.md) is the inverse.
- [`ch::simulate`](simulate.md) integrates it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bias_forces.html">
    <span class="label">Previous</span>
    <span class="title">bias_forces</span>
  </a>
  <a class="next-link" href="forward_kinematics.html">
    <span class="label">Next</span>
    <span class="title">forward_kinematics</span>
  </a>
</div>
<!-- apiref:nav:end -->
