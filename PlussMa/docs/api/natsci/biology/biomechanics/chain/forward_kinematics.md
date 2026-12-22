# `ch::forward_kinematics`

[Back to Chain dynamics](../chain.md)

The positions of the joints and centres of mass of a chain.

## Signature

```cpp
ch::Kinematics ch::forward_kinematics(
    const ch::Chain& c,
    const pluss::Series& q);
```

## What It Does

Accumulates the link orientations and lengths from the base to place every joint and every centre of mass in the plane. Joint 0 is the base at the origin; joint `i` is the distal end of link `i`, so the last one is the end point.

## Parameters

`c`
: The chain.

`q`
: Joint angles `[..., n]`, relative.

## Returns

`ch::Kinematics` with fields:

| Field | Type | Meaning |
|---|---|---|
| `joint_x`, `joint_y` | `Series` `[..., n + 1]` | Coordinates of the base followed by the distal end of each link. |
| `com_x`, `com_y` | `Series` `[..., n]` | Coordinates of each link's centre of mass. |

## Errors

None are raised.

## Practical Examples

### Example 1

A straight limb along `+x` and the same limb with the shank folded back by 90 degrees.

<!-- example: natsci/reference/chain/forward_kinematics_1.cpp -->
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
  const auto straight = ch::forward_kinematics(limb, pluss::make_series({0.0, 0.0}));
  out.writeln("straight: x =", straight.joint_x.items<double>(), " y =", straight.joint_y.items<double>());
  const auto bent = ch::forward_kinematics(limb, pluss::make_series({0.0, std::numbers::pi / 2.0}));
  out.writeln("bent:     x =", bent.joint_x.items<double>(), " y =", bent.joint_y.items<double>());
}
```

Output

```text
straight: x = [0.0000, 0.5000, 0.9000]  y = [0.0000, 0.0000, 0.0000]
bent:     x = [0.0000, 0.5000, 0.5000]  y = [0.0000, 0.0000, 0.4000]
```
<!-- /example -->

### Example 2

Angles are relative: raising the hip by 90 degrees turns the whole limb to point up, and the centres of mass move with it.

<!-- example: natsci/reference/chain/forward_kinematics_2.cpp -->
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
  const auto up = ch::forward_kinematics(limb, pluss::make_series({std::numbers::pi / 2.0, 0.0}));
  out.writeln("joints x =", up.joint_x.items<double>(), " y =", up.joint_y.items<double>());
  out.writeln("centres x =", up.com_x.items<double>(), " y =", up.com_y.items<double>());
}
```

Output

```text
joints x = [0.0000, 0.0000, 0.0000]  y = [0.0000, 0.5000, 0.9000]
centres x = [0.0000, 0.0000]  y = [0.2500, 0.7000]
```
<!-- /example -->

### Example 3

Lanes: the foot path of the limb over five knee angles, and the distance of the end point from the hip against the law of cosines `sqrt(l1^2 + l2^2 + 2 l1 l2 cos q2)`.

<!-- example: natsci/reference/chain/forward_kinematics_3.cpp -->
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
  const auto knee = pluss::series::linspace(0.0, 2.0, 5, pluss::ScalarType::Float64);
  const auto q = pluss::series::pile({knee.mul(0.0).add(0.3), knee}, -1);
  const auto k = ch::forward_kinematics(limb, q);
  const auto reach = k.joint_x.select(1, 2).square().add(k.joint_y.select(1, 2).square()).sqrt();
  out.writeln("shape of joint_x =", k.joint_x.sizes());
  out.writeln("reach  =", reach.items<double>());
  out.writeln("closed =", knee.cos().mul(2.0 * 0.5 * 0.4).add(0.5 * 0.5 + 0.4 * 0.4).sqrt().items<double>());
}
```

Output

```text
shape of joint_x = [5, 3]
reach  = [0.900000, 0.872372, 0.791278, 0.662038, 0.493499]
closed = [0.900000, 0.872372, 0.791278, 0.662038, 0.493499]
```
<!-- /example -->

## See Also

- [`ch::energy`](energy.md) uses the centre-of-mass heights.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="forward_dynamics.html">
    <span class="label">Previous</span>
    <span class="title">forward_dynamics</span>
  </a>
  <a class="next-link" href="energy.html">
    <span class="label">Next</span>
    <span class="title">energy</span>
  </a>
</div>
<!-- apiref:nav:end -->
