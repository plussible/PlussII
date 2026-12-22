# `ch::bias_forces`

[Back to Chain dynamics](../chain.md)

The torques that hold a chain on its current motion: gravity, Coriolis and centrifugal terms.

## Signature

```cpp
pluss::Series ch::bias_forces(
    const ch::Chain& c,
    const pluss::Series& q,
    const pluss::Series& qd);
```

## What It Does

The vector `h(q, qd)` in `M qdd + h = tau`: the joint torques needed at zero acceleration. At rest it is the gravity load of the limb; with motion it adds the Coriolis and centrifugal torques that couple the joints. Set the chain's gravity to 0 to see the velocity terms alone.

## Parameters

`c`
: The chain.

`q`, `qd`
: Joint angles and velocities `[..., n]`.

## Returns

A `Series` `[..., n]`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `q` and `qd` do not have one entry per joint.

## Practical Examples

### Example 1

Gravity load of a two-link limb at rest, against the closed form `(m1 c1 + m2 l1) g cos q1 + m2 c2 g cos(q1 + q2)` for the hip and `m2 c2 g cos(q1 + q2)` for the knee.

<!-- example: natsci/reference/chain/bias_forces_1.cpp -->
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
  const double q1 = 0.3, q2 = 0.9, g = 9.80665, m1 = 2.0, l1 = 0.5, c1 = 0.25, m2 = 1.5, c2 = 0.2;
  const auto h = ch::bias_forces(limb, pluss::make_series({q1, q2}), pluss::make_series({0.0, 0.0}));
  out.writeln("h =", h.items<double>());
  out.writeln("closed form =", std::vector<double>{(m1 * c1 + m2 * l1) * g * std::cos(q1) + m2 * c2 * g * std::cos(q1 + q2), m2 * c2 * g * std::cos(q1 + q2)});
}
```

Output

```text
h = [12.776868, 1.066055]
closed form = [12.776868, 1.066055]
```
<!-- /example -->

### Example 2

The velocity terms alone, with gravity off: `-m2 l1 c2 sin q2 (2 qd1 qd2 + qd2^2)` at the hip and `m2 l1 c2 sin q2 qd1^2` at the knee.

<!-- example: natsci/reference/chain/bias_forces_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0), 0.0);
  const double q2 = 0.9, w1 = 1.5, w2 = -2.0, k = 1.5 * 0.5 * 0.2 * std::sin(q2);
  const auto h = ch::bias_forces(limb, pluss::make_series({0.3, q2}), pluss::make_series({w1, w2}));
  out.writeln("h =", h.items<double>());
  out.writeln("closed form =", std::vector<double>{-k * (2.0 * w1 * w2 + w2 * w2), k * w1 * w1});
}
```

Output

```text
h = [0.234998, 0.264373]
closed form = [0.234998, 0.264373]
```
<!-- /example -->

### Example 3

Lanes: the gravity load at five knee angles, with the thigh held horizontal.

<!-- example: natsci/reference/chain/bias_forces_3.cpp -->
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
  const auto knee = pluss::series::linspace(0.0, 2.0, 5, pluss::ScalarType::Float64);
  const auto q = pluss::series::pile({knee.mul(0.0), knee}, -1);
  const auto h = ch::bias_forces(limb, q, q.mul(0.0));
  out.writeln("knee angle =", knee.items<double>());
  out.writeln("hip load   =", h.select(1, 0).items<double>());
  out.writeln("knee load  =", h.select(1, 1).items<double>());
}
```

Output

```text
knee angle = [0.0000, 0.5000, 1.0000, 1.5000, 2.0000]
hip load   = [15.2003, 14.8402, 13.8479, 12.4664, 11.0340]
knee load  = [2.9420, 2.5818, 1.5896, 0.2081, -1.2243]
```
<!-- /example -->

## See Also

- [`ch::mass_matrix`](mass_matrix.md) is the other half.
- [`ch::forward_dynamics`](forward_dynamics.md) combines both.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mass_matrix.html">
    <span class="label">Previous</span>
    <span class="title">mass_matrix</span>
  </a>
  <a class="next-link" href="forward_dynamics.html">
    <span class="label">Next</span>
    <span class="title">forward_dynamics</span>
  </a>
</div>
<!-- apiref:nav:end -->
