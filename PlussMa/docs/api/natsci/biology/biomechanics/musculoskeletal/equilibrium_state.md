# `ms::equilibrium_state`

[Back to Muscle-driven limbs](../musculoskeletal.md)

The resting state of a muscle-driven limb at a posture and activation.

## Signature

```cpp
ms::State ms::equilibrium_state(
    const ms::Moments& m,
    const mus::Params& mp,
    const pluss::Series& q,
    const pluss::Series& activation);
```

## What It Does

Builds the initial state for a simulation: joint angles `q` with zero velocity, the given activations, and for every muscle the normalised tendon force at which its fibre and tendon balance at the muscle-tendon length of that posture, from [`mus::isometric_equilibrium`](../muscle/isometric_equilibrium.md). A simulation that starts here begins with muscle states consistent with the posture, not with an arbitrary force.

## Parameters

`m`
: The moment description.

`mp`
: The muscle parameters; they may be vectors with one value per muscle.

`q`
: Joint angles `[..., J]`.

`activation`
: Activations `[..., M]`, between 0 and 1.

## Returns

`ms::State` with fields `q` and `qd` (joint angles and velocities `[..., J]`) and `activation` and `norm_tendon_force` (`[..., M]`).

## Errors

Raises `pluss::Error` when an activation is outside `[0, 1]`.

## Practical Examples

### Example 1

The start of an elbow simulation at 0.5 rad with activations 0.3 and 0.1: zero velocity and a tendon force for each muscle.

<!-- example: natsci/reference/musculoskeletal/equilibrium_state_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
  namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
  // an elbow: a flexor (moment arm +0.04 m) and an extensor (-0.03 m), both 0.3 m long at 0.5 rad
  const auto moments = ms::constant_arms(pluss::make_series({0.04, -0.03}).reshape({2, 1}), pluss::make_series({0.3, 0.3}), pluss::make_series({0.5}));
  // a forearm as a uniform rod of 1.5 kg and 0.3 m, driven by muscles of 150 N and 100 N maximum force
  const auto mass = pluss::make_series({1.5}), length = pluss::make_series({0.3});
  const auto forearm = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto max_force = pluss::make_series({150.0, 100.0});
  const mus::Params mp{.max_isometric_force = max_force};
  const auto s = ms::equilibrium_state(moments, mp, pluss::make_series({0.5}), pluss::make_series({0.3, 0.1}));
  out.writeln("q =", s.q.items<double>(), " qd =", s.qd.items<double>(), " activation =", s.activation.items<double>());
  out.writeln("normalised tendon force =", s.norm_tendon_force.items<double>());
}
```

Output

```text
q = [0.5000]  qd = [0.0000]  activation = [0.3000, 0.1000]
normalised tendon force = [0.3064, 0.1147]
```
<!-- /example -->

### Example 2

The state agrees with the muscle equilibrium at the length of the posture.

<!-- example: natsci/reference/musculoskeletal/equilibrium_state_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
  namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
  // an elbow: a flexor (moment arm +0.04 m) and an extensor (-0.03 m), both 0.3 m long at 0.5 rad
  const auto moments = ms::constant_arms(pluss::make_series({0.04, -0.03}).reshape({2, 1}), pluss::make_series({0.3, 0.3}), pluss::make_series({0.5}));
  // a forearm as a uniform rod of 1.5 kg and 0.3 m, driven by muscles of 150 N and 100 N maximum force
  const auto mass = pluss::make_series({1.5}), length = pluss::make_series({0.3});
  const auto forearm = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto max_force = pluss::make_series({150.0, 100.0});
  const mus::Params mp{.max_isometric_force = max_force};
  const auto q = pluss::make_series({0.9}), a = pluss::make_series({0.3, 0.1});
  const auto s = ms::equilibrium_state(moments, mp, q, a);
  const auto e = mus::isometric_equilibrium(a, ms::muscle_tendon_length(moments, q), mp);
  out.writeln("largest difference =", s.norm_tendon_force.sub(e.norm_tendon_force).abs().amax().item<double>());
}
```

Output

```text
largest difference = 0.00e+00
```
<!-- /example -->

### Example 3

Lanes: three postures at once, giving the muscle states of a range of angles.

<!-- example: natsci/reference/musculoskeletal/equilibrium_state_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
  namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
  // an elbow: a flexor (moment arm +0.04 m) and an extensor (-0.03 m), both 0.3 m long at 0.5 rad
  const auto moments = ms::constant_arms(pluss::make_series({0.04, -0.03}).reshape({2, 1}), pluss::make_series({0.3, 0.3}), pluss::make_series({0.5}));
  // a forearm as a uniform rod of 1.5 kg and 0.3 m, driven by muscles of 150 N and 100 N maximum force
  const auto mass = pluss::make_series({1.5}), length = pluss::make_series({0.3});
  const auto forearm = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto max_force = pluss::make_series({150.0, 100.0});
  const mus::Params mp{.max_isometric_force = max_force};
  const auto q = pluss::make_series({0.2, 0.5, 0.8}).unsqueeze(-1);
  const auto a = pluss::make_series({0.4, 0.4}).expand({3, 2});
  const auto s = ms::equilibrium_state(moments, mp, q, a);
  out.writeln("shape of the muscle state =", s.norm_tendon_force.sizes());
  out.writeln("flexor tendon force =", s.norm_tendon_force.select(1, 0).items<double>());
  out.writeln("extensor tendon force =", s.norm_tendon_force.select(1, 1).items<double>());
}
```

Output

```text
shape of the muscle state = [3, 2]
flexor tendon force = [0.4222, 0.4007, 0.3502]
extensor tendon force = [0.3631, 0.4007, 0.4219]
```
<!-- /example -->

## See Also

- [`ms::simulate`](simulate.md) takes the state as its start.
- [`mus::isometric_equilibrium`](../muscle/isometric_equilibrium.md) is the solution it uses.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="joint_torques.html">
    <span class="label">Previous</span>
    <span class="title">joint_torques</span>
  </a>
  <a class="next-link" href="rate.html">
    <span class="label">Next</span>
    <span class="title">rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
