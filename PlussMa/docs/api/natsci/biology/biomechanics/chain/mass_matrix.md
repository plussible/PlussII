# `ch::mass_matrix`

[Back to Chain dynamics](../chain.md)

The joint-space inertia matrix of a chain at a posture.

## Signature

```cpp
pluss::Series ch::mass_matrix(
    const ch::Chain& c,
    const pluss::Series& q);
```

## What It Does

The matrix `M(q)` in the equation of motion `M qdd + h = tau`: the torque needed to give unit angular acceleration at one joint with every velocity zero and gravity off. It is symmetric and positive definite and depends on the posture. Each column is one inverse-dynamics pass with a unit acceleration. The kinetic energy is `qd^T M qd / 2`.

## Parameters

`c`
: The chain.

`q`
: Joint angles `[..., n]`; leading axes are lanes.

## Returns

A `Series` `[..., n, n]`.

## Errors

None are raised.

## Practical Examples

### Example 1

A single rod: `M = I + m c^2 = m l^2 / 3`.

<!-- example: natsci/reference/chain/mass_matrix_1.cpp -->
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
  out.writeln("M =", ch::mass_matrix(rod, pluss::make_series({0.7})).select(0, 0).select(0, 0).item<double>(), " closed form", 3.0 * 0.6 * 0.6 / 3.0);
}
```

Output

```text
M = 0.360000  closed form 0.360000
```
<!-- /example -->

### Example 2

A two-link limb at 40 degrees of knee flexion, against the standard closed form with `M12 = I2 + m2 (c2^2 + l1 c2 cos q2)`.

<!-- example: natsci/reference/chain/mass_matrix_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const double q2 = 40.0 * std::numbers::pi / 180.0;
  const auto m = ch::mass_matrix(limb, pluss::make_series({0.3, q2}));
  const double m1 = 2.0, l1 = 0.5, c1 = 0.25, i1 = m1 * l1 * l1 / 12.0, m2 = 1.5, l2 = 0.4, c2 = 0.2, i2 = m2 * l2 * l2 / 12.0;
  out.writeln("M11 =", m.select(0, 0).select(0, 0).item<double>(), " closed form", i1 + i2 + m1 * c1 * c1 + m2 * (l1 * l1 + c2 * c2 + 2.0 * l1 * c2 * std::cos(q2)));
  out.writeln("M12 =", m.select(0, 0).select(0, 1).item<double>(), " closed form", i2 + m2 * (c2 * c2 + l1 * c2 * std::cos(q2)));
  out.writeln("M21 =", m.select(0, 1).select(0, 0).item<double>());
  out.writeln("M22 =", m.select(0, 1).select(0, 1).item<double>(), " closed form", i2 + m2 * c2 * c2);
}
```

Output

```text
M11 = 0.85148000  closed form 0.85148000
M12 = 0.19490667  closed form 0.19490667
M21 = 0.19490667
M22 = 0.08000000  closed form 0.08000000
```
<!-- /example -->

### Example 3

Posture dependence and lanes: the effective inertia at the hip falls as the knee flexes, which brings the shank closer to the hip axis. Five knee angles at once.

<!-- example: natsci/reference/chain/mass_matrix_3.cpp -->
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
  const auto m = ch::mass_matrix(limb, q);
  out.writeln("shape =", m.sizes());
  out.writeln("knee angle =", knee.items<double>());
  out.writeln("hip inertia M11 =", m.select(1, 0).select(1, 0).items<double>());
}
```

Output

```text
shape = [5, 2, 2]
knee angle = [0.0000, 0.5000, 1.0000, 1.5000, 2.0000]
hip inertia M11 = [0.9217, 0.8849, 0.7838, 0.6429, 0.4968]
```
<!-- /example -->

## See Also

- [`ch::bias_forces`](bias_forces.md) is the other half of the equation.
- [`ch::energy`](energy.md) uses it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="inverse_dynamics.html">
    <span class="label">Previous</span>
    <span class="title">inverse_dynamics</span>
  </a>
  <a class="next-link" href="bias_forces.html">
    <span class="label">Next</span>
    <span class="title">bias_forces</span>
  </a>
</div>
<!-- apiref:nav:end -->
