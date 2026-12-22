# `ms::constant_arms`

[Back to Muscle-driven limbs](../musculoskeletal.md)

Moment arms that do not depend on the joint angle.

## Signature

```cpp
ms::Moments ms::constant_arms(
    const pluss::Series& arms,
    const pluss::Series& reference_length,
    const pluss::Series& reference_angle);
```

## What It Does

Builds the description of how each muscle acts on each joint, with a fixed moment arm for every muscle and joint pair. The muscle-tendon length then changes linearly with the joint angle, `L_i = L0_i - sum_j r_ij (q_j - q_ref,j)`. For arms that vary with angle, fill the moment polynomial directly.

`ms::Moments` with fields:

| Field | Type | Meaning |
|---|---|---|
| `coefficients` | `Series` `[M, J, K]` | Polynomial coefficients of the moment arm of muscle `i` about joint `j`: `r_ij(q) = c_ij0 + c_ij1 q + ...`. |
| `reference_length` | `Series` `[M]` | Muscle-tendon length of each muscle at the reference angles. |
| `reference_angle` | `Series` `[J]` | The joint angles at which the reference lengths hold. |

The calls `muscles()` and `joints()` return `M` and `J`. A positive moment arm means the muscle's tension produces a positive (counter-clockwise) joint torque and shortens the muscle as the angle rises.

## Parameters

`arms`
: Moment arms in m `[M, J]`: one row per muscle, one column per joint; positive for a muscle that produces positive torque.

`reference_length`
: Muscle-tendon length of each muscle `[M]` at the reference angles.

`reference_angle`
: The reference joint angles `[J]`.

## Returns

`ms::Moments`, with the fields below (`coefficients` has a single polynomial term, the arm itself):

| Field | Type | Meaning |
|---|---|---|
| `coefficients` | `Series` `[M, J, K]` | Polynomial coefficients of the moment arm of muscle `i` about joint `j`: `r_ij(q) = c_ij0 + c_ij1 q + ...`. |
| `reference_length` | `Series` `[M]` | Muscle-tendon length of each muscle at the reference angles. |
| `reference_angle` | `Series` `[J]` | The joint angles at which the reference lengths hold. |

## Errors

None are raised.

## Practical Examples

### Example 1

An elbow with a flexor and an extensor: the numbers of muscles and joints and the stored coefficients.

<!-- example: natsci/reference/musculoskeletal/constant_arms_1.cpp -->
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
  out.writeln("muscles =", moments.muscles(), " joints =", moments.joints());
  out.writeln("coefficients shape =", moments.coefficients.sizes(), " values =", moments.coefficients.reshape({2}).items<double>());
}
```

Output

```text
muscles = 2  joints = 1
coefficients shape = [2, 1, 1]  values = [0.0400, -0.0300]
```
<!-- /example -->

### Example 2

Two joints and three muscles: the shoulder and elbow with a shoulder flexor, an elbow flexor and a two-joint muscle that crosses both.

<!-- example: natsci/reference/musculoskeletal/constant_arms_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto arms = pluss::make_series({0.05, 0.0,   0.0, 0.04,   0.03, 0.025}).reshape({3, 2});
  const auto moments = ms::constant_arms(arms, pluss::make_series({0.35, 0.28, 0.5}), pluss::make_series({0.0, 0.0}));
  out.writeln("muscles =", moments.muscles(), " joints =", moments.joints());
  out.writeln("moment arms at any posture:");
  const auto r = ms::moment_arms(moments, pluss::make_series({0.3, 1.0}));
  for (int i = 0; i < 3; ++i)
    out.writeln(r.select(0, i).items<double>());
}
```

Output

```text
muscles = 3  joints = 2
moment arms at any posture:
[0.0500, 0.0000]
[0.0000, 0.0400]
[0.0300, 0.0250]
```
<!-- /example -->

### Example 3

The length of a muscle changes by minus the moment arm times the joint rotation: flexing the elbow by 0.4 rad from the reference shortens the flexor by `0.04 * 0.4` and lengthens the extensor by `0.03 * 0.4`.

<!-- example: natsci/reference/musculoskeletal/constant_arms_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // an elbow: a flexor (moment arm +0.04 m) and an extensor (-0.03 m), both 0.3 m long at 0.5 rad
  const auto moments = ms::constant_arms(pluss::make_series({0.04, -0.03}).reshape({2, 1}), pluss::make_series({0.3, 0.3}), pluss::make_series({0.5}));
  out.writeln("lengths at 0.9 rad =", ms::muscle_tendon_length(moments, pluss::make_series({0.9})).items<double>(), " expected", std::vector<double>{0.3 - 0.04 * 0.4, 0.3 + 0.03 * 0.4});
}
```

Output

```text
lengths at 0.9 rad = [0.28400, 0.31200]  expected [0.28400, 0.31200]
```
<!-- /example -->

## See Also

- [`ms::moment_arms`](moment_arms.md), [`ms::muscle_tendon_length`](muscle_tendon_length.md) and [`ms::joint_torques`](joint_torques.md) use it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="moment_arms.html">
    <span class="label">Next</span>
    <span class="title">moment_arms</span>
  </a>
</div>
<!-- apiref:nav:end -->
