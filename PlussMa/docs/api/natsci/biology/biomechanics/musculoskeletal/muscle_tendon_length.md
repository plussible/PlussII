# `ms::muscle_tendon_length`

[Back to Muscle-driven limbs](../musculoskeletal.md)

The length of every muscle-tendon unit at a posture.

## Signature

```cpp
pluss::Series ms::muscle_tendon_length(
    const ms::Moments& m,
    const pluss::Series& q);
```

## What It Does

By the principle of virtual work the length of a muscle changes with a joint angle at the rate minus the moment arm, `dL_i / dq_j = -r_ij`. The length is therefore the reference length minus the integral of the moment arms from the reference angle to the current one, summed over joints: `L_i(q) = L0_i - sum_j integral of r_ij from q_ref,j to q_j`. The polynomial arms are integrated exactly. The result is the input of the muscle functions.

## Parameters

`m`
: The moment description.

`q`
: Joint angles `[..., J]`.

## Returns

A `Series` `[..., M]` in the units of the reference length.

## Errors

None are raised.

## Practical Examples

### Example 1

A varying arm integrated exactly: for `r = 0.03 + 0.04 q - 0.04 q^2` the length is `L0 - (0.03 q + 0.02 q^2 - 0.04 q^3 / 3)`.

<!-- example: natsci/reference/musculoskeletal/muscle_tendon_length_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const ms::Moments moments{.coefficients = pluss::make_series({0.03, 0.04, -0.04}).reshape({1, 1, 3}), .reference_length = pluss::make_series({0.3}), .reference_angle = pluss::make_series({0.0})};
  const auto q = pluss::make_series({0.4, 0.8, 1.2});
  out.writeln("length   =", ms::muscle_tendon_length(moments, q.unsqueeze(-1)).reshape({3}).items<double>());
  out.writeln("closed   =", q.mul(0.03).add(q.square().mul(0.02)).sub(q.pow(3.0).mul(0.04 / 3.0)).neg().add(0.3).items<double>());
}
```

Output

```text
length   = [0.285653, 0.270027, 0.258240]
closed   = [0.285653, 0.270027, 0.258240]
```
<!-- /example -->

### Example 2

Constant arms: lengths over a range of elbow angles. The flexor shortens and the extensor lengthens as the angle rises, and both are at the reference length 0.3 at 0.5 rad.

<!-- example: natsci/reference/musculoskeletal/muscle_tendon_length_2.cpp -->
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
  const auto l = ms::muscle_tendon_length(moments, q);
  out.writeln("angle =", q.reshape({4}).items<double>());
  out.writeln("flexor length =", l.select(1, 0).items<double>());
  out.writeln("extensor length =", l.select(1, 1).items<double>());
}
```

Output

```text
angle = [0.0000, 0.5000, 1.0000, 1.5000]
flexor length = [0.3200, 0.3000, 0.2800, 0.2600]
extensor length = [0.2850, 0.3000, 0.3150, 0.3300]
```
<!-- /example -->

### Example 3

A muscle crossing two joints sums the contributions of both.

<!-- example: natsci/reference/musculoskeletal/muscle_tendon_length_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const ms::Moments moments{.coefficients = pluss::make_series({0.04, 0.03}).reshape({1, 2, 1}), .reference_length = pluss::make_series({0.5}), .reference_angle = pluss::make_series({0.0, 0.0})};
  out.writeln("length =", ms::muscle_tendon_length(moments, pluss::make_series({0.5, 1.0})).items<double>(), " expected", 0.5 - 0.04 * 0.5 - 0.03 * 1.0);
}
```

Output

```text
length = [0.45000]  expected 0.45000
```
<!-- /example -->

## See Also

- [`ms::muscle_tendon_velocity`](muscle_tendon_velocity.md) is its time derivative.
- [`ms::equilibrium_state`](equilibrium_state.md) uses it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="moment_arms.html">
    <span class="label">Previous</span>
    <span class="title">moment_arms</span>
  </a>
  <a class="next-link" href="muscle_tendon_velocity.html">
    <span class="label">Next</span>
    <span class="title">muscle_tendon_velocity</span>
  </a>
</div>
<!-- apiref:nav:end -->
