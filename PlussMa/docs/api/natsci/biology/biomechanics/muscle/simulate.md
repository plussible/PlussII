# `mus::simulate`

[Back to Hill-type muscle](../muscle.md)

Integrate muscle activation and tendon force through time, by fourth-order Runge-Kutta.

## Signature

```cpp
mus::Path mus::simulate(
    const mus::Params& p,
    const mus::Signal& excitation,
    const mus::Signal& mtu_length,
    const mus::Signal& mtu_velocity,
    const pluss::Series& activation0,
    const pluss::Series& norm_tendon_force0,
    double t0,
    double t1,
    std::int64_t steps);
```

## What It Does

Follows the two states of a muscle-tendon unit, the activation and the normalised tendon force, from `t0` to `t1`. Excitation, muscle-tendon length and its velocity are functions of time, so the unit can be driven by a recorded activation, a joint motion or both. The fibre velocity is recovered from the force balance with the force-velocity curve, so the activation must stay above zero.

`mus::Params` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `max_isometric_force` | `Coeff` | 1000 | Maximum force the muscle can produce, in N. Scales every force. |
| `optimal_fiber_length` | `Coeff` | 0.1 | Fibre length at which active force is greatest, in m. |
| `tendon_slack_length` | `Coeff` | 0.2 | Tendon length at which it begins to carry force, in m. Lengthening it moves the whole muscle-tendon range to longer lengths. |
| `pennation_at_optimal` | `Coeff` | 0 | Angle between fibres and tendon at the optimal length, in radians. Nonzero values keep the fibre width constant as it shortens. |
| `max_contraction_velocity` | `Coeff` | 10 | Maximum shortening speed in optimal fibre lengths per second. |
| `activation_time` | `Coeff` | 0.015 | Time constant of activation, in s. |
| `deactivation_time` | `Coeff` | 0.060 | Time constant of deactivation, in s. |
| `tendon_strain_at_one` | `Coeff` | 0.049 | Tendon strain at the maximum isometric force. Raise it for a more compliant tendon. |
| `passive_strain_at_one` | `Coeff` | 0.6 | Fibre strain at which the passive force equals the maximum isometric force. |
| `fiber_damping` | `Coeff` | 0 | Normalised damping of the fibre; zero is the undamped muscle. |
| `width_scale` | `Coeff` | 1 | Horizontal scale of the active force-length curve: values above 1 widen the working range. |
| `activation_smoothing` | `double` | 0.1 | Sharpness of the switch between activation and deactivation speed. |
| `curves` | `std::shared_ptr<const muscle::Curves>` | empty | When set, for example from [`ml::curves`](../millard/curves.md), the muscle uses these smooth curves in place of the closed forms. |

A `Coeff` is a plain number or a `Series` with one value per lane (muscle, subject, parameter set).

## Parameters

`p`
: The muscle parameters.

`excitation`, `mtu_length`, `mtu_velocity`
: Functions `(t) -> Series` giving the inputs at time `t`, with a shape that broadcasts with the state.

`activation0`, `norm_tendon_force0`
: Initial state; start from [`mus::isometric_equilibrium`](isometric_equilibrium.md) for a unit at rest. The initial activation must exceed zero.

`t0`, `t1`
: Start and end times, `t1 >= t0`.

`steps`
: Number of equal Runge-Kutta steps, at least 1.

## Returns

`mus::Path` with fields:

| Field | Type | Meaning |
|---|---|---|
| `times` | `std::vector<double>` | The `steps + 1` times from `t0` to `t1`. |
| `activation` | `std::vector<Series>` | Activation at each time. |
| `norm_tendon_force` | `std::vector<Series>` | Normalised tendon force at each time. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `steps < 1` or `t1 < t0`.

## Practical Examples

### Example 1

A step in excitation with the length held: the activation rises towards 1 and the tendon force settles at the isometric equilibrium force for that activation.

<!-- example: natsci/reference/muscle/simulate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const mus::Params p;
  const auto one = pluss::make_series({1.0}), zero = pluss::make_series({0.0}), a0 = pluss::make_series({0.01});
  const auto start = mus::isometric_equilibrium(a0, pluss::make_series({0.3}), p);
  const auto path = mus::simulate(p, [&](double) { return one; }, [&](double) { return pluss::make_series({0.3}); }, [&](double) { return zero; }, a0, start.norm_tendon_force, 0.0, 1.0, 400);
  for (std::size_t i : {0, 40, 100, 400})
    out.writeln("t =", path.times[i], " activation =", path.activation[i].items<double>(), " normalised tendon force =", path.norm_tendon_force[i].items<double>());
  const auto steady = mus::isometric_equilibrium(one, pluss::make_series({0.3}), p);
  out.writeln("isometric equilibrium at a = 1 =", steady.norm_tendon_force.items<double>());
}
```

Output

```text
t = 0.0000  activation = [0.0100]  normalised tendon force = [0.0274]
t = 0.1000  activation = [0.9725]  normalised tendon force = [0.9119]
t = 0.2500  activation = [0.9998]  normalised tendon force = [0.9505]
t = 1.0000  activation = [1.0000]  normalised tendon force = [0.9508]
isometric equilibrium at a = 1 = [0.9508]
```
<!-- /example -->

### Example 2

Release: excitation drops from 1 to 0.05 after 0.3 s, starting from an activation of 0.1, and the activation falls to that level with the tendon force following it, with the smooth curves in use.

<!-- example: natsci/reference/muscle/simulate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
  mus::Params p;
  p.curves = ml::curves();
  const auto length = pluss::make_series({0.3}), zero = pluss::make_series({0.0}), a0 = pluss::make_series({0.1});
  const auto start = mus::isometric_equilibrium(a0, length, p);
  const auto path = mus::simulate(p, [&](double t) { return pluss::make_series({t < 0.3 ? 1.0 : 0.05}); }, [&](double) { return length; }, [&](double) { return zero; }, a0, start.norm_tendon_force, 0.0, 0.8, 400);
  for (std::size_t i : {100, 150, 200, 300, 400})
    out.writeln("t =", path.times[i], " activation =", path.activation[i].items<double>(), " normalised tendon force =", path.norm_tendon_force[i].items<double>());
}
```

Output

```text
t = 0.2000  activation = [0.9991]  normalised tendon force = [0.9535]
t = 0.3000  activation = [0.9894]  normalised tendon force = [0.9604]
t = 0.4000  activation = [0.0578]  normalised tendon force = [0.0610]
t = 0.6000  activation = [0.0500]  normalised tendon force = [0.0500]
t = 0.8000  activation = [0.0500]  normalised tendon force = [0.0500]
```
<!-- /example -->

### Example 3

Lanes: three muscles of different strength driven together; forces scale with `max_isometric_force` while the normalised states are the same.

<!-- example: natsci/reference/muscle/simulate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const mus::Params p{.max_isometric_force = pluss::make_series({500.0, 1000.0, 2000.0})};
  const auto ones = pluss::make_series({1.0, 1.0, 1.0}), zeros = pluss::make_series({0.0, 0.0, 0.0});
  const auto start = mus::isometric_equilibrium(ones.mul(0.01), ones.mul(0.3), p);
  const auto path = mus::simulate(p, [&](double) { return ones; }, [&](double) { return ones.mul(0.3); }, [&](double) { return zeros; }, ones.mul(0.01), start.norm_tendon_force, 0.0, 0.5, 200);
  out.writeln("final activation =", path.activation.back().items<double>());
  out.writeln("final normalised tendon force =", path.norm_tendon_force.back().items<double>());
}
```

Output

```text
final activation = [1.0000, 1.0000, 1.0000]
final normalised tendon force = [0.9508, 0.9508, 0.9508]
```
<!-- /example -->

### Example 4

An invalid time span is rejected.

<!-- example: natsci/reference/muscle/simulate_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const mus::Params p;
  const auto one = pluss::make_series({1.0});
  try {
    mus::simulate(p, [&](double) { return one; }, [&](double) { return one.mul(0.3); }, [&](double) { return one.mul(0.0); }, one.mul(0.01), one.mul(0.0), 1.0, 0.0, 10);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: muscle::simulate: need steps >= 1 and t1 >= t0
```
<!-- /example -->

## See Also

- [`mus::activation_rate`](activation_rate.md) is the activation part.
- [`mus::isometric_equilibrium`](isometric_equilibrium.md) is the steady state the simulation settles to when the length is held.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isometric_equilibrium.html">
    <span class="label">Previous</span>
    <span class="title">isometric_equilibrium</span>
  </a>
</div>
<!-- apiref:nav:end -->
