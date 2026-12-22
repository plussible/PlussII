# `mus::activation_rate`

[Back to Hill-type muscle](../muscle.md)

The rate of change of muscle activation for a given neural excitation.

## Signature

```cpp
pluss::Series mus::activation_rate(
    const pluss::Series& activation,
    const pluss::Series& excitation,
    const mus::Params& p);
```

## What It Does

Activation follows excitation with first-order dynamics whose speed depends on whether the muscle is activating or deactivating, and on the current activation: `da/dt = [(f + 1/2) / (tau_a (1/2 + 3a/2)) + (1/2 - f)(1/2 + 3a/2) / tau_d] (e - a)` with `f = tanh(b (e - a)) / 2`. It is zero when activation equals excitation, positive when the excitation is higher and negative when it is lower. Deactivation is slower than activation in the defaults. [`mus::simulate`](simulate.md) integrates it together with the tendon force.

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

`activation`
: Current activation `[...]`, between 0 and 1.

`excitation`
: Neural excitation, same shape.

`p`
: The muscle parameters; this function uses `activation_time`, `deactivation_time` and `activation_smoothing`.

## Returns

A `Series` shaped like `activation`: `da/dt` per second.

## Errors

None are raised.

## Practical Examples

### Example 1

Activation catching up with excitation from `a = 0` to `e = 1`, against the formula, and at the equilibrium `a = e`.

<!-- example: natsci/reference/muscle/activation_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const mus::Params p;
  const double f = std::tanh(0.1) / 2.0, z = 0.5;
  out.writeln("rate at a = 0, e = 1 =", mus::activation_rate(pluss::make_series({0.0}), pluss::make_series({1.0}), p).items<double>(), " closed form", (f + 0.5) / (0.015 * z) + (0.5 - f) * z / 0.060);
  out.writeln("rate at a = e = 0.4  =", mus::activation_rate(pluss::make_series({0.4}), pluss::make_series({0.4}), p).items<double>());
}
```

Output

```text
rate at a = 0, e = 1 = [77.0626]  closed form 77.0626
rate at a = e = 0.4  = [0.0000]
```
<!-- /example -->

### Example 2

Deactivation is slower: from `a = 1` the rate towards `e = 0` is much smaller in size than the activation rate from `a = 0` to `e = 1`, and changing the time constants changes it.

<!-- example: natsci/reference/muscle/activation_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const mus::Params p;
  const mus::Params slow{.activation_time = 0.03, .deactivation_time = 0.12};
  const auto a = pluss::make_series({0.0, 1.0}), e = pluss::make_series({1.0, 0.0});
  out.writeln("default =", mus::activation_rate(a, e, p).items<double>());
  out.writeln("slower  =", mus::activation_rate(a, e, slow).items<double>());
}
```

Output

```text
default = [77.0626, -33.3333]
slower  = [38.5313, -16.6667]
```
<!-- /example -->

### Example 3

Lanes: activation rates at five activation levels for a full excitation.

<!-- example: natsci/reference/muscle/activation_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::series::linspace(0.0, 1.0, 5, pluss::ScalarType::Float64);
  out.writeln("activation =", a.items<double>());
  out.writeln("rate       =", mus::activation_rate(a, a.mul(0.0).add(1.0), mus::Params{}).items<double>());
}
```

Output

```text
activation = [0.0000, 0.2500, 0.5000, 0.7500, 1.0000]
rate       = [77.0626, 35.7696, 18.9476, 8.5572, 0.0000]
```
<!-- /example -->

## See Also

- [`mus::simulate`](simulate.md) integrates it.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tendon_force_length.html">
    <span class="label">Previous</span>
    <span class="title">tendon_force_length</span>
  </a>
  <a class="next-link" href="isometric_equilibrium.html">
    <span class="label">Next</span>
    <span class="title">isometric_equilibrium</span>
  </a>
</div>
<!-- apiref:nav:end -->
