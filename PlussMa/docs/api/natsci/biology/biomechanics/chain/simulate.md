# `ch::simulate`

[Back to Chain dynamics](../chain.md)

Integrate the motion of a chain under torque feedback, by fourth-order Runge-Kutta.

## Signature

```cpp
ch::Path ch::simulate(
    const ch::Chain& c,
    const ch::Torque& torque,
    const pluss::Series& q0,
    const pluss::Series& qd0,
    double t0,
    double t1,
    std::int64_t steps,
    const std::function<pluss::Series(double t, const pluss::Series& q)>& end_force = nullptr);
```

## What It Does

Steps the forward dynamics from `t0` to `t1` in equal steps with the classical Runge-Kutta scheme. The torque is a callback `(t, q, qd) -> Series`, so it can be a feedback law (a joint controller, a spring, a muscle model) as well as a fixed schedule; an optional second callback supplies an external end force that depends on time and posture, for example a ground reaction. The result records every step.

## Parameters

`c`
: The chain.

`torque`
: The actuator torques `[n]` as a function of time, angles and velocities. Return zeros for a passive limb.

`q0`, `qd0`
: Initial angles and velocities `[n]`.

`t0`, `t1`
: Start and end times, `t1 >= t0`.

`steps`
: Number of equal steps, at least 1. The error of the scheme falls as the fourth power of the step.

`end_force`
: Optional callback `(t, q) -> (Fx, Fy)` for an external end-point force.

## Returns

`ch::Path` with fields:

| Field | Type | Meaning |
|---|---|---|
| `times` | `std::vector<double>` | The `steps + 1` times, from `t0` to `t1`. |
| `q` | `std::vector<Series>` | The joint angles at each time. |
| `qd` | `std::vector<Series>` | The joint velocities at each time. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `steps < 1` or `t1 < t0`.

## Practical Examples

### Example 1

A point-mass pendulum released near the hanging position swings at `sqrt(g / l)`: the simulated angle against the small-angle solution `-pi/2 + 0.01 cos(w t)`.

<!-- example: natsci/reference/chain/simulate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  // a point mass of 1 kg at the end of a massless 1 m link: centre of mass at the end, no inertia about it
  const auto bob = ch::make(pluss::make_series({1.0}), pluss::make_series({1.0}), pluss::make_series({1.0}), pluss::make_series({0.0}));
  const double w = std::sqrt(9.80665), q0 = -std::numbers::pi / 2.0 + 0.01;
  const auto passive = [](double, const pluss::Series &q, const pluss::Series &) { return q.mul(0.0); };
  const auto path = ch::simulate(bob, passive, pluss::make_series({q0}), pluss::make_series({0.0}), 0.0, 2.0, 200);
  out.writeln("steps =", path.times.size() - 1);
  for (std::size_t i : {50, 100, 200})
    out.writeln("t =", path.times[i], " difference from the small-angle solution =", path.q[i].items<double>()[0] - (-std::numbers::pi / 2.0 + 0.01 * std::cos(w * path.times[i])));
}
```

Output

```text
steps = 200
t = 5.00e-01  difference from the small-angle solution = 9.81e-08
t = 1.00e+00  difference from the small-angle solution = 1.97e-09
t = 2.00e+00  difference from the small-angle solution = -7.88e-09
```
<!-- /example -->

### Example 2

Energy conservation: a double pendulum released from rest at a large angle with no torque keeps its total energy over two seconds to a few parts in a million.

<!-- example: natsci/reference/chain/simulate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto passive = [](double, const pluss::Series &q, const pluss::Series &) { return q.mul(0.0); };
  const auto q0 = pluss::make_series({0.2, 1.0}), qd0 = pluss::make_series({0.0, 0.0});
  const auto path = ch::simulate(limb, passive, q0, qd0, 0.0, 2.0, 1000);
  const double start = ch::energy(limb, q0, qd0).total().item<double>();
  for (std::size_t i : {0, 500, 1000})
    out.writeln("t =", path.times[i], " energy drift =", ch::energy(limb, path.q[i], path.qd[i]).total().item<double>() - start);
}
```

Output

```text
t = 0.000e+00  energy drift = 0.000e+00
t = 1.000e+00  energy drift = -1.257e-07
t = 2.000e+00  energy drift = -1.538e-06
```
<!-- /example -->

### Example 3

Torque feedback and gravity compensation: a rod pulled towards 0.5 rad by a proportional-derivative law with gain 50 and damping 10, plus the bias torques. The angle at four times.

<!-- example: natsci/reference/chain/simulate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  // a uniform rod of 3 kg and 0.6 m: centre of mass at the middle, inertia m l^2 / 12 about it
  const auto mass = pluss::make_series({3.0}), length = pluss::make_series({0.6});
  const auto rod = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto hold = [&](double, const pluss::Series &q, const pluss::Series &qd) {
    return ch::bias_forces(rod, q, qd).sub(q.sub(0.5).mul(50.0)).sub(qd.mul(10.0));
  };
  const auto path = ch::simulate(rod, hold, pluss::make_series({0.0}), pluss::make_series({0.0}), 0.0, 3.0, 300);
  for (std::size_t i : {0, 30, 100, 300})
    out.writeln("t =", path.times[i], " angle =", path.q[i].reshape({-1}).select(0, 0));
}
```

Output

```text
t = 0.00000  angle = 0.00000
t = 0.30000  angle = 0.39881
t = 1.00000  angle = 0.49896
t = 3.00000  angle = 0.50000
```
<!-- /example -->

### Example 4

An end force that balances the torque: a 30 N load hangs on the limb, and the torque from inverse dynamics is applied at the starting posture. The limb stays where it is.

<!-- example: natsci/reference/chain/simulate_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  // a thigh and shank as uniform rods
  const auto mass = pluss::make_series({2.0, 1.5}), length = pluss::make_series({0.5, 0.4});
  const auto limb = ch::make(mass, length, length.mul(0.5), mass.mul(length.square()).div(12.0));
  const auto q0 = pluss::make_series({0.2, 0.5}), zero = pluss::make_series({0.0, 0.0}), load = pluss::make_series({0.0, -30.0});
  const auto hold = ch::inverse_dynamics(limb, q0, zero, zero, load);
  const auto path = ch::simulate(limb, [&](double, const pluss::Series &, const pluss::Series &) { return hold; }, q0, zero, 0.0, 0.5, 100, [&](double, const pluss::Series &) { return load; });
  out.writeln("largest displacement =", path.q.back().sub(q0).abs().amax().item<double>());
}
```

Output

```text
largest displacement = 3.23e-14
```
<!-- /example -->

### Example 5

Invalid time spans are rejected.

<!-- example: natsci/reference/chain/simulate_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ch = pluss::subsp::natsci::biology::biomechanics::chain;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // a point mass of 1 kg at the end of a massless 1 m link: centre of mass at the end, no inertia about it
  const auto bob = ch::make(pluss::make_series({1.0}), pluss::make_series({1.0}), pluss::make_series({1.0}), pluss::make_series({0.0}));
  const auto passive = [](double, const pluss::Series &q, const pluss::Series &) { return q.mul(0.0); };
  try {
    ch::simulate(bob, passive, pluss::make_series({0.0}), pluss::make_series({0.0}), 1.0, 0.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: chain::simulate: need steps >= 1 and t1 >= t0
```
<!-- /example -->

## See Also

- [`ch::forward_dynamics`](forward_dynamics.md) is the right-hand side.
- [`ch::energy`](energy.md) checks the result.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="energy.html">
    <span class="label">Previous</span>
    <span class="title">energy</span>
  </a>
</div>
<!-- apiref:nav:end -->
