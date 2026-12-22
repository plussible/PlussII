# `ch::energy`

[Back to Chain dynamics](../chain.md)

The kinetic and potential energy of a chain.

## Signature

```cpp
ch::Energy ch::energy(
    const ch::Chain& c,
    const pluss::Series& q,
    const pluss::Series& qd);
```

## What It Does

The kinetic energy is `qd^T M(q) qd / 2` and the potential energy `g sum m_i y_i` over the centres of mass, with `y = 0` at the base. Their sum is conserved by a motion with no torque and no end force, which makes it the check on an integration and a measure of the work done by the actuators.

## Parameters

`c`
: The chain.

`q`, `qd`
: Joint angles and velocities `[..., n]`.

## Returns

`ch::Energy` with fields `kinetic` and `potential`, `Series` `[...]`, and the call `total()` for their sum.

## Errors

None are raised.

## Practical Examples

### Example 1

A rod at rest and vertical stores `m g c` of potential energy; spinning horizontally at 2 rad/s it holds `(I + m c^2) qd^2 / 2` of kinetic energy.

<!-- example: natsci/reference/chain/energy_1.cpp -->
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
  const auto up = ch::energy(rod, pluss::make_series({std::numbers::pi / 2.0}), pluss::make_series({0.0}));
  out.writeln("up: kinetic =", up.kinetic.item<double>(), " potential =", up.potential.item<double>(), " m g c =", 3.0 * 9.80665 * 0.3);
  const auto spin = ch::energy(rod, pluss::make_series({0.0}), pluss::make_series({2.0}));
  out.writeln("spinning: kinetic =", spin.kinetic.item<double>(), " closed form", 0.5 * (3.0 * 0.36 / 3.0) * 4.0, " total =", spin.total().item<double>());
}
```

Output

```text
up: kinetic = 0.000000  potential = 8.825985  m g c = 8.825985
spinning: kinetic = 0.720000  closed form 0.720000  total = 0.720000
```
<!-- /example -->

### Example 2

Lanes: the energy of a limb at five knee angles and a fixed velocity.

<!-- example: natsci/reference/chain/energy_2.cpp -->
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
  const auto q = pluss::series::pile({knee.mul(0.0).add(0.3), knee}, -1);
  const auto qd = q.mul(0.0).add(1.0);
  const auto e = ch::energy(limb, q, qd);
  out.writeln("kinetic   =", e.kinetic.items<double>());
  out.writeln("potential =", e.potential.items<double>());
  out.writeln("total     =", e.total().items<double>());
}
```

Output

```text
kinetic   = [0.7308, 0.6941, 0.5929, 0.4521, 0.3060]
potential = [4.4920, 5.7330, 6.4574, 6.4876, 5.8164]
total     = [5.2228, 6.4271, 7.0503, 6.9397, 6.1224]
```
<!-- /example -->

### Example 3

Gravity off: the potential energy is zero at every posture.

<!-- example: natsci/reference/chain/energy_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0), 0.0);
  const auto e = ch::energy(limb, pluss::make_series({0.3, 0.9}), pluss::make_series({1.0, -1.0}));
  out.writeln("potential =", e.potential.item<double>(), " kinetic =", e.kinetic.item<double>());
}
```

Output

```text
potential = 0.0000  kinetic = 0.2708
```
<!-- /example -->

## See Also

- [`ch::simulate`](simulate.md) generates motions whose energy this checks.
- [`ch::mass_matrix`](mass_matrix.md) is used for the kinetic energy.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="forward_kinematics.html">
    <span class="label">Previous</span>
    <span class="title">forward_kinematics</span>
  </a>
  <a class="next-link" href="simulate.html">
    <span class="label">Next</span>
    <span class="title">simulate</span>
  </a>
</div>
<!-- apiref:nav:end -->
