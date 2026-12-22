# `ms::moment_arms`

[Back to Muscle-driven limbs](../musculoskeletal.md)

The moment arm of every muscle about every joint at a posture.

## Signature

```cpp
pluss::Series ms::moment_arms(
    const ms::Moments& m,
    const pluss::Series& q);
```

## What It Does

Evaluates the moment-arm polynomials at the joint angles: `r_ij(q_j) = c_ij0 + c_ij1 q_j + c_ij2 q_j^2 + ...`. A moment arm that varies with angle, such as a muscle that wraps around a bone, is described by its polynomial coefficients; one that does not is built with [`ms::constant_arms`](constant_arms.md). The matrix is what turns tendon forces into joint torques and joint velocities into muscle velocities.

## Parameters

`m`
: The moment description, see [`ms::constant_arms`](constant_arms.md).

`q`
: Joint angles `[..., J]`; leading axes are lanes (time samples, subjects).

## Returns

A `Series` `[..., M, J]`.

## Errors

None are raised.

## Practical Examples

### Example 1

A moment arm that peaks mid-range, `r(q) = 0.03 + 0.04 q - 0.04 q^2` (largest, 0.04 m, at 0.5 rad), at five angles.

<!-- example: natsci/reference/musculoskeletal/moment_arms_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const ms::Moments moments{.coefficients = pluss::make_series({0.03, 0.04, -0.04}).reshape({1, 1, 3}), .reference_length = pluss::make_series({0.3}), .reference_angle = pluss::make_series({0.0})};
  const auto q = pluss::make_series({0.0, 0.25, 0.5, 0.75, 1.0}).unsqueeze(-1);
  out.writeln("angle =", q.squeeze(-1).items<double>());
  out.writeln("arm   =", ms::moment_arms(moments, q).reshape({5}).items<double>());
}
```

Output

```text
angle = [0.0000, 0.2500, 0.5000, 0.7500, 1.0000]
arm   = [0.0300, 0.0375, 0.0400, 0.0375, 0.0300]
```
<!-- /example -->

### Example 2

Constant arms ignore the posture: the same matrix at every sample of a swing, with the lanes in the leading axis.

<!-- example: natsci/reference/musculoskeletal/moment_arms_2.cpp -->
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
  const auto q = pluss::make_series({0.0, 0.5, 1.0, 1.5}).unsqueeze(-1);
  const auto r = ms::moment_arms(moments, q);
  out.writeln("shape =", r.sizes());
  out.writeln("flexor arms =", r.select(1, 0).reshape({4}).items<double>(), " extensor arms =", r.select(1, 1).reshape({4}).items<double>());
}
```

Output

```text
shape = [4, 2, 1]
flexor arms = [0.0400, 0.0400, 0.0400, 0.0400]  extensor arms = [-0.0300, -0.0300, -0.0300, -0.0300]
```
<!-- /example -->

### Example 3

Two joints: a muscle that crosses both has an arm about each; angles are per joint.

<!-- example: natsci/reference/musculoskeletal/moment_arms_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const ms::Moments moments{.coefficients = pluss::make_series({0.04, 0.0,   0.03, 0.02}).reshape({2, 2, 1}), .reference_length = pluss::make_series({0.3, 0.4}), .reference_angle = pluss::make_series({0.0, 0.0})};
  const auto r = ms::moment_arms(moments, pluss::make_series({0.6, 1.2}));
  out.writeln("shape =", r.sizes());
  out.writeln("muscle 0 =", r.select(0, 0).items<double>(), " muscle 1 =", r.select(0, 1).items<double>());
}
```

Output

```text
shape = [2, 2]
muscle 0 = [0.0400, 0.0000]  muscle 1 = [0.0300, 0.0200]
```
<!-- /example -->

## See Also

- [`ms::muscle_tendon_length`](muscle_tendon_length.md) integrates it.
- [`ms::joint_torques`](joint_torques.md) multiplies it by the tendon forces.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="constant_arms.html">
    <span class="label">Previous</span>
    <span class="title">constant_arms</span>
  </a>
  <a class="next-link" href="muscle_tendon_length.html">
    <span class="label">Next</span>
    <span class="title">muscle_tendon_length</span>
  </a>
</div>
<!-- apiref:nav:end -->
