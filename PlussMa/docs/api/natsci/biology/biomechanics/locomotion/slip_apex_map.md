# `loc::slip_apex_map`

[Back to Legged locomotion](../locomotion.md)

One step of the spring-loaded inverted pendulum from one flight apex to the next.

## Signature

```cpp
loc::SlipStep loc::slip_apex_map(
    const loc::SlipParams& p,
    const pluss::Series& y_apex,
    const pluss::Series& v_x,
    double dt = 2e-4,
    std::int64_t max_steps = 20000);
```

## What It Does

A running or hopping body is a point mass on a massless linear leg spring. The model is run from the top of a flight phase (height `y_apex`, horizontal speed `v_x`) through the next flight, the stance on the spring, and the following flight up to its apex, with the leg landing at the fixed angle `attack_angle` above the ground. Flight is an exact parabola; stance integrates

```{math}
m \ddot x = k (L_0 - L) \frac{x - x_f}{L}, \qquad m \ddot y = k (L_0 - L) \frac{y}{L} - m g, \qquad L = \sqrt{(x - x_f)^2 + y^2}
```

by fourth-order Runge-Kutta, and liftoff is located by a secant refinement where the leg returns to its rest length. The map `(y_apex, v_x) -> (next y_apex, next v_x)` is the object of gait analysis: its fixed points are periodic gaits and their stability follows from its derivative. Mechanical energy `g y + v_x^2 / 2` per unit mass is conserved from apex to apex.

`loc::SlipParams` with fields:

| Field | Type | Default | Meaning |
|---|---|---|---|
| `mass` | `Coeff` | 80 | Body mass in kg. |
| `stiffness` | `Coeff` | 20000 | Leg spring stiffness in N/m. |
| `rest_length` | `Coeff` | 1 | Leg rest length in m. |
| `attack_angle` | `Coeff` | 1.2 | Leg angle above the ground at touchdown, in radians. |
| `gravity` | `double` | 9.80665 | Gravitational acceleration. |

Each `Coeff` is a plain number or a `Series` with one value per lane.

## Parameters

`p`
: The model parameters, see above.

`y_apex`
: Height of the mass at the starting apex `[...]`. It must exceed the touchdown height `L0 sin(attack_angle)`, or the leg never lands and the step is reported invalid.

`v_x`
: Horizontal speed at the apex `[...]`. Leading axes are lanes.

`dt`
: Step of the stance integration in seconds. Smaller steps reduce the integration error.

`max_steps`
: Cap on the number of stance steps. A stance not finished by then is reported invalid.

## Returns

`loc::SlipStep` with fields:

| Field | Type | Meaning |
|---|---|---|
| `apex_height` | `Series` | Height at the next apex. |
| `apex_speed` | `Series` | Horizontal speed at the next apex. |
| `stance_time` | `Series` | Duration of the stance in seconds. |
| `peak_force` | `Series` | Largest leg force in N. |
| `valid` | `Series` (Bool) | True when the leg landed, the stance ended in liftoff, and an apex followed. |

## Errors

None are raised; an infeasible step has `valid` false.

## Practical Examples

### Example 1

Energy conservation from apex to apex: with these parameters the next apex has the same `g y + v_x^2 / 2`, up to the integration error.

<!-- example: natsci/reference/locomotion/slip_apex_map_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const loc::SlipParams p{.mass = 80.0, .stiffness = 20000.0, .rest_length = 1.0, .attack_angle = 1.2};
  const auto y = pluss::make_series({1.05}), v = pluss::make_series({4.0});
  const auto step = loc::slip_apex_map(p, y, v);
  out.writeln("valid =", step.valid.items<bool>(), " next apex height =", step.apex_height.items<double>(), " speed =", step.apex_speed.items<double>());
  out.writeln("energy before =", y.mul(9.80665).add(v.square().mul(0.5)).items<double>(), " after =", step.apex_height.mul(9.80665).add(step.apex_speed.square().mul(0.5)).items<double>());
  out.writeln("stance time =", step.stance_time.items<double>(), " peak force =", step.peak_force.items<double>());
}
```

Output

```text
valid = [true]  next apex height = [1.068952]  speed = [3.953264]
energy before = [18.296982]  after = [18.296982]
stance time = [0.186145]  peak force = [3385.087454]
```
<!-- /example -->

### Example 2

Lanes: three angles of attack at once. A steeper leg gives a shorter stance and a smaller peak force, and the next apex falls from 1.44 m to 0.92 m as the angle rises.

<!-- example: natsci/reference/locomotion/slip_apex_map_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto angle = pluss::make_series({1.1, 1.2, 1.3});
  const loc::SlipParams p{.mass = 80.0, .stiffness = 20000.0, .rest_length = 1.0, .attack_angle = angle};
  const auto y = angle.mul(0.0).add(1.1), v = angle.mul(0.0).add(4.0);
  const auto step = loc::slip_apex_map(p, y, v);
  out.writeln("attack angle =", angle.items<double>(), " valid =", step.valid.items<bool>());
  out.writeln("stance time  =", step.stance_time.items<double>());
  out.writeln("peak force   =", step.peak_force.items<double>());
  out.writeln("next apex    =", step.apex_height.items<double>());
}
```

Output

```text
attack angle = [1.1000, 1.2000, 1.3000]  valid = [true, true, true]
stance time  = [0.1963, 0.1879, 0.1786]
peak force   = [4559.6313, 3764.0367, 2988.6463]
next apex    = [1.4369, 1.1189, 0.9219]
```
<!-- /example -->

### Example 3

Steps that cannot happen: an apex below the touchdown height `L0 sin(alpha)` has no flight to land from, so it is reported invalid, while a feasible apex in the same call is valid.

<!-- example: natsci/reference/locomotion/slip_apex_map_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const loc::SlipParams p{.mass = 80.0, .stiffness = 20000.0, .rest_length = 1.0, .attack_angle = 1.2};
  const auto y = pluss::make_series({0.90, 1.05});
  const auto step = loc::slip_apex_map(p, y, pluss::make_series({4.0, 4.0}));
  out.writeln("touchdown height =", std::sin(1.2));
  out.writeln("apex heights =", y.items<double>(), " valid =", step.valid.items<bool>());
}
```

Output

```text
touchdown height = 0.9320
apex heights = [0.9000, 1.0500]  valid = [false, true]
```
<!-- /example -->

### Example 4

The integration step: a coarser stance step `dt` changes the next apex height only slightly.

<!-- example: natsci/reference/locomotion/slip_apex_map_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace loc = pluss::subsp::natsci::biology::biomechanics::locomotion;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const loc::SlipParams p{.mass = 80.0, .stiffness = 20000.0, .rest_length = 1.0, .attack_angle = 1.2};
  const auto y = pluss::make_series({1.05}), v = pluss::make_series({4.0});
  const auto fine = loc::slip_apex_map(p, y, v, 1e-5).apex_height.amax().item<double>();
  for (double dt : {1e-3, 2e-4, 5e-5})
    out.writeln("dt =", dt, " difference from dt = 1e-5 =", loc::slip_apex_map(p, y, v, dt).apex_height.amax().item<double>() - fine);
}
```

Output

```text
dt = 1.000e-03  difference from dt = 1e-5 = -2.931e-10
dt = 2.000e-04  difference from dt = 1e-5 = -4.685e-13
dt = 5.000e-05  difference from dt = 1e-5 = 1.998e-15
```
<!-- /example -->

## See Also

- [`loc::lipm_state`](lipm_state.md) is the walking template.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="lipm_state.html">
    <span class="label">Next</span>
    <span class="title">lipm_state</span>
  </a>
</div>
<!-- apiref:nav:end -->
