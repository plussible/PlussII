# `ms::simulate`

[Back to Muscle-driven limbs](../musculoskeletal.md)

Integrate the coupled motion of muscles and limb through time.

## Signature

```cpp
ms::Path ms::simulate(
    const ch::Chain& c,
    const ms::Moments& m,
    const mus::Params& mp,
    const pluss::Series& max_force,
    const ms::Excitation& excitation,
    const ms::State& s0,
    double t0,
    double t1,
    std::int64_t steps);
```

## What It Does

Steps [`ms::rate`](rate.md) from `t0` to `t1` by fourth-order Runge-Kutta, with the neural excitation given as a function of time. The state holds the joint angles and velocities of the limb and the activation and tendon force of every muscle, so the result is a muscle-driven movement: the excitation of the flexor and extensor decides how the limb moves against gravity.

## Parameters

`c`
: The chain.

`m`
: The moment description.

`mp`
: The muscle parameters.

`max_force`
: Maximum isometric force of each muscle `[M]`, N.

`excitation`
: A function `(t) -> Series` `[..., M]`, with values above zero.

`s0`
: The initial state, usually from [`ms::equilibrium_state`](equilibrium_state.md).

`t0`, `t1`
: Start and end times, `t1 >= t0`.

`steps`
: Number of Runge-Kutta steps, at least 1.

## Returns

`ms::Path` with fields `times` (`std::vector<double>`, `steps + 1` values) and `states` (`std::vector<ms::State>`, one per time).

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `steps < 1` or `t1 < t0`.

## Practical Examples

### Example 1

A flexor burst: the flexor is fully excited and the extensor kept low, and the forearm flexes against gravity. Angle and flexor activation at six times.

<!-- example: natsci/reference/musculoskeletal/simulate_1.cpp -->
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
  const auto s0 = ms::equilibrium_state(moments, mp, pluss::make_series({0.0}), pluss::make_series({0.05, 0.05}));
  const auto path = ms::simulate(forearm, moments, mp, max_force, [](double) { return pluss::make_series({1.0, 0.05}); }, s0, 0.0, 0.25, 125);
  for (std::size_t i : {0, 25, 50, 75, 100, 125})
    out.writeln("t =", path.times[i], " angle =", path.states[i].q.items<double>(), " flexor activation =", path.states[i].activation.items<double>()[0]);
}
```

Output

```text
t = 0.0000  angle = [0.0000]  flexor activation = 0.0500
t = 0.0500  angle = [-0.0065]  flexor activation = 0.8567
t = 0.1000  angle = [0.0800]  flexor activation = 0.9730
t = 0.1500  angle = [0.2756]  flexor activation = 0.9949
t = 0.2000  angle = [0.5445]  flexor activation = 0.9990
t = 0.2500  angle = [0.8617]  flexor activation = 0.9998
```
<!-- /example -->

### Example 2

Without muscle force the limb is passive: with zero maximum force the simulated angle equals the angle of the chain alone, released from the same posture.

<!-- example: natsci/reference/musculoskeletal/simulate_2.cpp -->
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
  const auto weak = pluss::make_series({0.0, 0.0});
  const auto s0 = ms::equilibrium_state(moments, mp, pluss::make_series({0.3}), pluss::make_series({0.3, 0.3}));
  const auto path = ms::simulate(forearm, moments, mp, weak, [](double) { return pluss::make_series({0.3, 0.3}); }, s0, 0.0, 0.1, 50);
  const auto free_fall = ch::simulate(forearm, [](double, const pluss::Series &q, const pluss::Series &) { return q.mul(0.0); }, pluss::make_series({0.3}), pluss::make_series({0.0}), 0.0, 0.1, 50);
  out.writeln("angle at 0.1 s: muscle-limb", path.states.back().q.items<double>(), " chain alone", free_fall.q.back().items<double>());
  out.writeln("difference =", path.states.back().q.sub(free_fall.q.back()).abs().items<double>());
}
```

Output

```text
angle at 0.1 s: muscle-limb [6.34e-02]  chain alone [6.34e-02]
difference = [0.00e+00]
```
<!-- /example -->

### Example 3

Lanes: three flexor excitation levels simulated at once, for the same limb. The final angle rises with the excitation.

<!-- example: natsci/reference/musculoskeletal/simulate_3.cpp -->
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
  const auto level = pluss::make_series({0.2, 0.5, 1.0});
  const auto a0 = pluss::series::pile({level.mul(0.0).add(0.05), level.mul(0.0).add(0.05)}, -1);
  const auto s0 = ms::equilibrium_state(moments, mp, pluss::make_series({0.0}).expand({3, 1}), a0);
  const auto path = ms::simulate(forearm, moments, mp, max_force, [&](double) { return pluss::series::pile({level, level.mul(0.0).add(0.05)}, -1); }, s0, 0.0, 0.3, 150);
  out.writeln("flexor excitation =", level.items<double>());
  out.writeln("angle at 0.3 s =", path.states.back().q.reshape({3}).items<double>());
}
```

Output

```text
flexor excitation = [0.2000, 0.5000, 1.0000]
angle at 0.3 s = [-0.7933, 0.1583, 1.2151]
```
<!-- /example -->

### Example 4

An invalid time span is rejected.

<!-- example: natsci/reference/musculoskeletal/simulate_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ms = pluss::subsp::natsci::biology::biomechanics::musculoskeletal;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
  namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
  // an elbow: a flexor (moment arm +0.04 m) and an extensor (-0.03 m), both 0.3 m long at 0.5 rad
  const auto moments = ms::constant_arms(pluss::make_series({0.04, -0.03}).reshape({2, 1}), pluss::make_series({0.3, 0.3}), pluss::make_series({0.5}));
  // a forearm as a uniform rod of 1.5 kg and 0.3 m, driven by muscles of 150 N and 100 N maximum force
  const auto mass = pluss::make_series({1.5}), length = pluss::make_series({0.3});
  const auto forearm = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto max_force = pluss::make_series({150.0, 100.0});
  const mus::Params mp{.max_isometric_force = max_force};
  const auto s0 = ms::equilibrium_state(moments, mp, pluss::make_series({0.5}), pluss::make_series({0.1, 0.1}));
  try {
    ms::simulate(forearm, moments, mp, max_force, [](double) { return pluss::make_series({0.1, 0.1}); }, s0, 1.0, 0.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: musculoskeletal::simulate: need steps >= 1 and t1 >= t0
```
<!-- /example -->

## See Also

- [`ms::rate`](rate.md) is the right-hand side.
- [`ms::equilibrium_state`](equilibrium_state.md) builds the start.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rate.html">
    <span class="label">Previous</span>
    <span class="title">rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
