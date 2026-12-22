# `ch::inverse_dynamics`

[Back to Chain dynamics](../chain.md)

The joint torques that produce a given motion: the recursive Newton-Euler solution.

## Signature

```cpp
pluss::Series ch::inverse_dynamics(
    const ch::Chain& c,
    const pluss::Series& q,
    const pluss::Series& qd,
    const pluss::Series& qdd,
    const pluss::Series& end_force = pluss::series::undefined());
```

## What It Does

Given joint angles, velocities and accelerations, finds the torque each joint actuator must apply to link `i`, counter-clockwise positive, by a recursive Newton-Euler pass: accelerations propagate outwards from the base, forces and torques propagate back from the free end. It includes gravity, the Coriolis and centrifugal terms, and optionally the load of an external force on the end of the last link, such as a ground reaction or a held weight. It is exact for the model, not an approximation, and is the tool for estimating muscle demands from measured motion. [`ch::forward_dynamics`](forward_dynamics.md) is its inverse.

## Parameters

`c`
: The chain from [`ch::make`](make.md).

`q`, `qd`, `qdd`
: Joint angles, velocities and accelerations `[..., n]`. Leading axes are lanes: time samples, subjects or parameter sets.

`end_force`
: Optional force `(Fx, Fy)` `[..., 2]` that the environment applies to the distal end of the last link. Omit it for a free end.

## Returns

A `Series` `[..., n]` of joint torques.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `q`, `qd` and `qdd` do not have one entry per joint.

## Practical Examples

### Example 1

A single uniform rod, at rest and horizontal, accelerating at 2 rad/s^2: the torque is `(I + m c^2) qdd + m g c cos q`.

<!-- example: natsci/reference/chain/inverse_dynamics_1.cpp -->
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
  const double m = 3.0, l = 0.6, c = 0.3, inertia = m * l * l / 12.0;
  const auto tau = ch::inverse_dynamics(rod, pluss::make_series({0.0}), pluss::make_series({0.0}), pluss::make_series({2.0}));
  out.writeln("torque =", tau.items<double>(), " closed form", (inertia + m * c * c) * 2.0 + m * 9.80665 * c);
}
```

Output

```text
torque = [9.545985]  closed form 9.545985
```
<!-- /example -->

### Example 2

A held load: a force of 20 N downwards on the end of the horizontal rod adds the torque `20 l` to the weight of the rod.

<!-- example: natsci/reference/chain/inverse_dynamics_2.cpp -->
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
  const auto free_end = ch::inverse_dynamics(rod, zero, zero, zero);
  const auto loaded = ch::inverse_dynamics(rod, zero, zero, zero, pluss::make_series({0.0, -20.0}));
  out.writeln("free end =", free_end.items<double>(), " loaded =", loaded.items<double>(), " difference", loaded.sub(free_end).items<double>(), " 20 l =", 20.0 * 0.6);
}
```

Output

```text
free end = [8.825985]  loaded = [20.825985]  difference [12.000000]  20 l = 12.000000
```
<!-- /example -->

### Example 3

Lanes: the torques of a two-link limb at five time samples of a swing, one call. The first row is the hip torque, the second the knee.

<!-- example: natsci/reference/chain/inverse_dynamics_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto t = pluss::series::linspace(0.0, 1.0, 5, pluss::ScalarType::Float64);
  const auto q = pluss::series::pile({t.mul(0.8).sub(0.4), t.mul(-0.6)}, -1);
  const auto qd = pluss::series::pile({t.mul(0.0).add(0.8), t.mul(0.0).sub(0.6)}, -1);
  const auto tau = ch::inverse_dynamics(limb, q, qd, q.mul(0.0));
  out.writeln("shape =", tau.sizes());
  out.writeln("hip  =", tau.select(1, 0).items<double>());
  out.writeln("knee =", tau.select(1, 1).items<double>());
}
```

Output

```text
shape = [5, 2]
hip  = [14.0004, 14.7641, 15.0423, 14.8254, 14.1232]
knee = [2.7098, 2.7493, 2.7822, 2.8088, 2.8291]
```
<!-- /example -->

### Example 4

A wrong number of joints is rejected.

<!-- example: natsci/reference/chain/inverse_dynamics_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  try {
    ch::inverse_dynamics(limb, pluss::make_series({0.0}), pluss::make_series({0.0}), pluss::make_series({0.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: chain: q, qdot, qddot must have one entry per joint
```
<!-- /example -->

## See Also

- [`ch::forward_dynamics`](forward_dynamics.md) is the inverse problem.
- [`ch::mass_matrix`](mass_matrix.md) and [`ch::bias_forces`](bias_forces.md) are its parts.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="make.html">
    <span class="label">Previous</span>
    <span class="title">make</span>
  </a>
  <a class="next-link" href="mass_matrix.html">
    <span class="label">Next</span>
    <span class="title">mass_matrix</span>
  </a>
</div>
<!-- apiref:nav:end -->
