# `ms::rate`

[Back to Muscle-driven limbs](../musculoskeletal.md)

The time derivative of the full muscle-limb state.

## Signature

```cpp
ms::Derivative ms::rate(
    const ch::Chain& c,
    const ms::Moments& m,
    const mus::Params& mp,
    const pluss::Series& max_force,
    const ms::State& s,
    const pluss::Series& excitation,
    const pluss::Series& end_force = pluss::series::undefined());
```

## What It Does

The right-hand side of the coupled model at one instant. The muscles' tendon forces become joint torques ([`ms::joint_torques`](joint_torques.md)), the chain gives the joint accelerations ([`ch::forward_dynamics`](../chain/forward_dynamics.md)), the joint motion gives each muscle its length and velocity, and the muscle model gives the activation and tendon-force rates ([`mus::state_rate`](../muscle/simulate.md)). [`ms::simulate`](simulate.md) integrates it.

## Parameters

`c`
: The chain from [`ch::make`](../chain/make.md).

`m`
: The moment description.

`mp`
: The muscle parameters.

`max_force`
: Maximum isometric force of each muscle `[M]`, N.

`s`
: The state.

`excitation`
: Neural excitation `[..., M]`.

`end_force`
: Optional external force on the end of the last link `[..., 2]`.

## Returns

`ms::Derivative` with fields `q`, `qd` (the time derivatives of angle and velocity: the velocity and the acceleration), `a` and `ft` (the rates of activation and normalised tendon force), shaped like the state.

## Errors

None are raised; the activation must exceed zero.

## Practical Examples

### Example 1

At the equilibrium state with excitation equal to activation the activations do not change, and the joint acceleration is that of the chain under the muscle torque.

<!-- example: natsci/reference/musculoskeletal/rate_1.cpp -->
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
  const auto a = pluss::make_series({0.3, 0.1});
  const auto s = ms::equilibrium_state(moments, mp, pluss::make_series({0.5}), a);
  const auto d = ms::rate(forearm, moments, mp, max_force, s, a);
  out.writeln("dq =", d.q.items<double>(), " dqd =", d.qd.items<double>());
  out.writeln("da =", d.a.items<double>(), " dft =", d.ft.items<double>());
}
```

Output

```text
dq = [0.0000]  dqd = [-9.8264]
da = [0.0000, 0.0000]  dft = [-0.0000, -0.0000]
```
<!-- /example -->

### Example 2

The joint acceleration is exactly the chain's forward dynamics under the muscle torque.

<!-- example: natsci/reference/musculoskeletal/rate_2.cpp -->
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
  const auto a = pluss::make_series({0.6, 0.2});
  const auto s = ms::equilibrium_state(moments, mp, pluss::make_series({0.7}), a);
  const auto d = ms::rate(forearm, moments, mp, max_force, s, a);
  const auto torque = ms::joint_torques(moments, s.q, s.norm_tendon_force.mul(max_force));
  const auto direct = ch::forward_dynamics(forearm, s.q, s.qd, torque);
  out.writeln("acceleration =", d.qd.items<double>(), " difference from forward_dynamics =", d.qd.sub(direct).abs().items<double>());
}
```

Output

```text
acceleration = [1.95e+01]  difference from forward_dynamics = [0.00e+00]
```
<!-- /example -->

### Example 3

Excitation above activation raises the activation, and an end force changes the acceleration: a load of 20 N pulling down on the hand.

<!-- example: natsci/reference/musculoskeletal/rate_3.cpp -->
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
  const auto a = pluss::make_series({0.3, 0.1});
  const auto s = ms::equilibrium_state(moments, mp, pluss::make_series({0.5}), a);
  const auto burst = ms::rate(forearm, moments, mp, max_force, s, pluss::make_series({1.0, 0.1}));
  out.writeln("activation rates with a flexor burst =", burst.a.items<double>());
  const auto free_hand = ms::rate(forearm, moments, mp, max_force, s, a);
  const auto loaded = ms::rate(forearm, moments, mp, max_force, s, a, pluss::make_series({0.0, -20.0}));
  out.writeln("acceleration without and with the load =", free_hand.qd.items<double>(), loaded.qd.items<double>());
}
```

Output

```text
activation rates with a flexor burst = [31.4323, 0.0000]
acceleration without and with the load = [-9.8264] [-126.8374]
```
<!-- /example -->

## See Also

- [`ms::simulate`](simulate.md) integrates it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="equilibrium_state.html">
    <span class="label">Previous</span>
    <span class="title">equilibrium_state</span>
  </a>
  <a class="next-link" href="simulate.html">
    <span class="label">Next</span>
    <span class="title">simulate</span>
  </a>
</div>
<!-- apiref:nav:end -->
