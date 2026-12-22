# `ms::joint_torques`

[Back to Muscle-driven limbs](../musculoskeletal.md)

The joint torques produced by the tendon forces of all muscles.

## Signature

```cpp
pluss::Series ms::joint_torques(
    const ms::Moments& m,
    const pluss::Series& q,
    const pluss::Series& tendon_force);
```

## What It Does

Each muscle pulls on every joint it crosses with a lever arm equal to its moment arm: `tau_j = sum_i r_ij F_i`. The tendon forces `F_i` are in newtons, for example the normalised tendon force from the muscle model times the maximum isometric force. The torques feed [`ch::forward_dynamics`](../chain/forward_dynamics.md).

## Parameters

`m`
: The moment description.

`q`
: Joint angles `[..., J]`.

`tendon_force`
: Tendon forces in N `[..., M]`.

## Returns

A `Series` `[..., J]` of joint torques in N m.

## Errors

None are raised.

## Practical Examples

### Example 1

A flexor pulling with 500 N and an extensor with 200 N: the net torque is `0.04 * 500 - 0.03 * 200 = 14`.

<!-- example: natsci/reference/musculoskeletal/joint_torques_1.cpp -->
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
  out.writeln("torque =", ms::joint_torques(moments, pluss::make_series({0.5}), pluss::make_series({500.0, 200.0})).items<double>());
}
```

Output

```text
torque = [14.0000]
```
<!-- /example -->

### Example 2

Co-contraction: equal forces in the flexor and extensor give a net torque `(0.04 - 0.03) F`, with a larger stiffness but a small net effect.

<!-- example: natsci/reference/musculoskeletal/joint_torques_2.cpp -->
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
  const auto force = pluss::make_series({100.0, 200.0, 400.0});
  const auto torque = ms::joint_torques(moments, pluss::make_series({0.5}).expand({3, 1}), pluss::series::pile({force, force}, -1));
  out.writeln("force each =", force.items<double>(), " net torque =", torque.reshape({3}).items<double>());
}
```

Output

```text
force each = [100.0000, 200.0000, 400.0000]  net torque = [1.0000, 2.0000, 4.0000]
```
<!-- /example -->

### Example 3

Two joints: a muscle crossing both loads them with different arms.

<!-- example: natsci/reference/musculoskeletal/joint_torques_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const ms::Moments moments{.coefficients = pluss::make_series({0.05, 0.0,   0.03, 0.02}).reshape({2, 2, 1}), .reference_length = pluss::make_series({0.3, 0.4}), .reference_angle = pluss::make_series({0.0, 0.0})};
  out.writeln("torques =", ms::joint_torques(moments, pluss::make_series({0.3, 0.9}), pluss::make_series({300.0, 400.0})).items<double>(), " expected", std::vector<double>{0.05 * 300.0 + 0.03 * 400.0, 0.02 * 400.0});
}
```

Output

```text
torques = [27.0000, 8.0000]  expected [27.0000, 8.0000]
```
<!-- /example -->

## See Also

- [`ms::moment_arms`](moment_arms.md) gives the arms used.
- [`ms::rate`](rate.md) uses it in the coupled model.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="muscle_tendon_velocity.html">
    <span class="label">Previous</span>
    <span class="title">muscle_tendon_velocity</span>
  </a>
  <a class="next-link" href="equilibrium_state.html">
    <span class="label">Next</span>
    <span class="title">equilibrium_state</span>
  </a>
</div>
<!-- apiref:nav:end -->
