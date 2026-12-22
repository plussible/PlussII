# `ml::curves`

[Back to Smooth muscle curves](../millard.md)

The four smooth muscle curves packaged for the muscle functions.

## Signature

```cpp
std::shared_ptr<const muscle::Curves> ml::curves(
    const ml::ActiveParams& a = {},
    const ml::VelocityParams& v = {},
    const ml::PassiveParams& p = {},
    const ml::TendonParams& t = {});
```

## What It Does

Builds the active, force-velocity, passive and tendon curves from their parameters and wraps them, with the inverse of the force-velocity curve, its slope and the tendon inverse and stiffness, as the set of functions that the muscle functions take in `muscle::Params::curves`. With no argument the standard smooth curves are used; with the field left empty the muscle functions use the closed-form curves instead. The same equilibrium and dynamics code then runs with either family.

`ml::ActiveParams` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `min_length` | `double` | 0.4441 | Normalised fibre length where the active force starts: shorter fibres give only `minimum_value`. Raise it for a muscle that cannot shorten as far. |
| `transition_length` | `double` | 0.73 | Length where the ascending limb changes from steep to shallow. |
| `max_length` | `double` | 1.8123 | Length beyond which the active force is back at `minimum_value`. Lower it for a muscle with a narrower working range. |
| `shallow_slope` | `double` | 0.8616 | Slope of the shallow ascending limb. |
| `minimum_value` | `double` | 0.1 | Active force outside the working range. |
| `curviness` | `double` | 1 | Between 0 (nearly straight segments with sharp corners) and 1 (smooth rounded corners). |

`ml::VelocityParams` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `max_eccentric_multiplier` | `double` | 1.4 | Force multiplier at the maximum lengthening speed. Raise it for muscle that resists stretch more. |
| `concentric_slope_at_vmax` | `double` | 0 | Slope at the maximum shortening speed. |
| `concentric_slope_near_vmax` | `double` | 0.25 | Slope of the curve just before it, which sets how sharply force falls to zero. |
| `isometric_slope` | `double` | 5 | Slope at zero velocity: how quickly force changes when the speed changes from isometric. |
| `eccentric_slope_at_vmax` | `double` | 0 | Slope at the maximum lengthening speed. |
| `eccentric_slope_near_vmax` | `double` | 0.15 | Slope just before it. |
| `concentric_curviness`, `eccentric_curviness` | `double` | 0.6, 0.9 | Corner rounding of the shortening and lengthening sides, 0 to 1. |

`ml::PassiveParams` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `strain_at_zero_force` | `double` | 0 | Fibre strain where passive force begins: the slack length of the fibre. |
| `strain_at_one_force` | `double` | 0.7 | Fibre strain at which the passive force equals the maximum isometric force. Lower it for a stiffer muscle. |
| `low_force_stiffness` | `double` | 0.2 | Slope of the first, toe region. |
| `stiffness_at_one_force` | `double` | -1 | Slope at unit force; a negative value selects `2 / (strain_at_one_force - strain_at_zero_force)`. |
| `curviness` | `double` | 0.75 | Corner rounding, 0 to 1. |

`ml::TendonParams` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `strain_at_one_force` | `double` | 0.049 | Tendon strain at the maximum isometric force. Raise it for a more compliant tendon. |
| `stiffness_at_one_force` | `double` | -1 | Slope at unit force; a negative value selects `1.375 / strain_at_one_force`. |
| `force_at_toe_end` | `double` | 2/3 | Normalised force where the toe region ends and the curve becomes nearly linear. |
| `curviness` | `double` | 0.5 | Corner rounding, 0 to 1. |

## Parameters

`a`, `v`, `p`, `t`
: Parameters of the active, force-velocity, passive and tendon curves. Each defaults to the standard curve.

## Returns

`std::shared_ptr<const muscle::Curves>`. `muscle::Curves` has these members, each a function of normalised quantities that accepts any `Series`:

| Member | Argument | Returns |
|---|---|---|
| `active` | Normalised fibre length | Active force-length multiplier. |
| `passive` | Normalised fibre length | Passive force, in units of the maximum isometric force. |
| `force_velocity` | Normalised fibre velocity, shortening negative | Force-velocity multiplier. |
| `force_velocity_inverse` | A force-velocity multiplier | The fibre velocity that gives it. |
| `force_velocity_slope` | Normalised fibre velocity | The slope of the force-velocity curve. |
| `tendon_length_from_force` | Normalised tendon force | Normalised tendon length. |
| `tendon_stiffness` | Normalised tendon length | Slope of the tendon force-length curve. |

Pass it as the `curves` field of `muscle::Params` to use these curves in the muscle functions.

## Errors

None are raised.

## Practical Examples

### Example 1

The packaged curves at normalised lengths and velocities.

<!-- example: natsci/reference/millard/curves_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto c = ml::curves();
  const auto l = pluss::make_series({0.6, 1.0, 1.4});
  out.writeln("active  =", c->active(l).items<double>());
  out.writeln("passive =", c->passive(l.add(0.3)).items<double>());
  out.writeln("force-velocity =", c->force_velocity(pluss::make_series({-0.5, 0.0, 0.5})).items<double>());
}
```

Output

```text
active  = [0.4511, 1.0000, 0.5437]
passive = [0.0000, 0.1261, 1.0000]
force-velocity = [0.1581, 1.0000, 1.3311]
```
<!-- /example -->

### Example 2

The inverse functions undo the curves: force-velocity multiplier to velocity, and tendon force to tendon length.

<!-- example: natsci/reference/millard/curves_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto c = ml::curves();
  const auto v = pluss::make_series({-0.8, -0.2, 0.3, 0.9});
  out.writeln("velocity round trip error =", c->force_velocity_inverse(c->force_velocity(v)).sub(v).abs().amax().item<double>());
  const auto f = pluss::make_series({0.1, 0.5, 1.0, 1.5});
  out.print_defaults(PrintOptions{}.fixed(5));
  out.writeln("tendon length at forces =", c->tendon_length_from_force(f).items<double>());
  out.writeln("tendon stiffness there  =", c->tendon_stiffness(c->tendon_length_from_force(f)).items<double>());
}
```

Output

```text
velocity round trip error = 5.55e-16
tendon length at forces = [1.01002, 1.03086, 1.04900, 1.06682]
tendon stiffness there  = [13.85214, 24.26931, 28.06122, 28.06122]
```
<!-- /example -->

### Example 3

Customised curves: a narrower active range, a stronger eccentric response, a stiffer passive muscle and a compliant tendon, compared with the standard set.

<!-- example: natsci/reference/millard/curves_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto standard = ml::curves();
  const auto custom = ml::curves({.min_length = 0.6, .max_length = 1.5}, {.max_eccentric_multiplier = 1.8}, {.strain_at_one_force = 0.5}, {.strain_at_one_force = 0.08});
  const auto l = pluss::make_series({0.7, 1.0, 1.4});
  out.writeln("active   =", standard->active(l).items<double>(), custom->active(l).items<double>());
  out.writeln("eccentric =", standard->force_velocity(pluss::make_series({1.0})).items<double>(), custom->force_velocity(pluss::make_series({1.0})).items<double>());
  out.writeln("passive  =", standard->passive(l.add(0.3)).items<double>(), custom->passive(l.add(0.3)).items<double>());
  out.writeln("tendon length at unit force =", standard->tendon_length_from_force(pluss::make_series({1.0})).items<double>(), custom->tendon_length_from_force(pluss::make_series({1.0})).items<double>());
}
```

Output

```text
active   = [0.7670, 1.0000, 0.5437] [0.6699, 1.0000, 0.1907]
eccentric = [1.4000] [1.8000]
passive  = [0.0000, 0.1261, 1.0000] [0.0000, 0.2920, 1.8000]
tendon length at unit force = [1.0490] [1.0800]
```
<!-- /example -->

## See Also

- [`muscle::isometric_equilibrium`](../muscle/isometric_equilibrium.md) and [`muscle::simulate`](../muscle/simulate.md) take the curves in their parameters.
- [`ml::active_force_length`](active_force_length.md), [`ml::force_velocity`](force_velocity.md), [`ml::passive_force_length`](passive_force_length.md) and [`ml::tendon_force_length`](tendon_force_length.md) are the four curves.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tendon_force_length.html">
    <span class="label">Previous</span>
    <span class="title">tendon_force_length</span>
  </a>
</div>
<!-- apiref:nav:end -->
