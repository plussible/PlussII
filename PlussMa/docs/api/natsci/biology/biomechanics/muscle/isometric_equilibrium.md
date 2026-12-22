# `mus::isometric_equilibrium`

[Back to Hill-type muscle](../muscle.md)

The force of a muscle-tendon unit held at a fixed length.

## Signature

```cpp
mus::Equilibrium mus::isometric_equilibrium(
    const pluss::Series& activation,
    const pluss::Series& mtu_length,
    const mus::Params& p,
    int iterations = 80);
```

## What It Does

At a fixed total muscle-tendon length with the fibre not moving, the tendon force equals the fibre force along the tendon: `f_T = cos(alpha) (a f_act(l) + f_pas(l))`, where `l` follows from the tendon length. The function finds the normalised tendon force that balances these by bisection on all lanes at once. Use it to draw the force-length relation of a whole muscle-tendon unit, where tendon stretch moves the fibre away from the length that the joint angle alone would suggest.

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
: Activation `[...]`, between 0 and 1.

`mtu_length`
: Total muscle-tendon length in m, same shape.

`p`
: The muscle parameters.

`iterations`
: Bisection steps; the default gives full double precision.

## Returns

`mus::Equilibrium` with fields:

| Field | Type | Meaning |
|---|---|---|
| `norm_tendon_force` | `Series` | Tendon force in units of the maximum isometric force. |
| `norm_fiber_length` | `Series` | Fibre length in optimal fibre lengths. |
| `tendon_length` | `Series` | Tendon length in m. |
| `force` | `Series` | Force along the tendon, in N. |
| `residual` | `Series` | Remaining imbalance between tendon and fibre force at the solution, a diagnostic. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when an activation lies outside `[0, 1]`.

## Practical Examples

### Example 1

A unit at its optimal length plus slack: with no pennation the force along the tendon is the fibre force at the equilibrium fibre length, `Fmax (a f_act + f_pas)`.

<!-- example: natsci/reference/muscle/isometric_equilibrium_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const mus::Params p;
  const auto e = mus::isometric_equilibrium(pluss::make_series({1.0}), pluss::make_series({0.3}), p);
  const auto fibre = e.norm_fiber_length;
  out.writeln("force =", e.force.items<double>(), " fibre length =", fibre.items<double>(), " tendon length =", e.tendon_length.items<double>());
  out.writeln("fibre force =", mus::active_force_length(fibre).add(mus::passive_force_length(fibre)).mul(1000.0).items<double>(), " residual =", e.residual.items<double>());
}
```

Output

```text
force = [950.7647]  fibre length = [0.9043]  tendon length = [0.2096]
fibre force = [950.7647]  residual = [0.0000]
```
<!-- /example -->

### Example 2

Lanes: the force-length relation of the whole unit at full activation, over muscle-tendon lengths 0.24 to 0.34 m, together with the same relation at half activation.

<!-- example: natsci/reference/muscle/isometric_equilibrium_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const mus::Params p;
  const auto length = pluss::series::linspace(0.24, 0.34, 6, pluss::ScalarType::Float64);
  out.writeln("length =", length.items<double>());
  out.writeln("force at a = 1   =", mus::isometric_equilibrium(length.mul(0.0).add(1.0), length, p).force.items<double>());
  out.writeln("force at a = 0.5 =", mus::isometric_equilibrium(length.mul(0.0).add(0.5), length, p).force.items<double>());
}
```

Output

```text
length = [0.24, 0.26, 0.28, 0.30, 0.32, 0.34]
force at a = 1   = [24.80, 171.80, 723.83, 950.76, 986.46, 695.16]
force at a = 0.5 = [12.75, 105.13, 385.82, 494.21, 500.44, 424.64]
```
<!-- /example -->

### Example 3

A pennated muscle with the smooth curves: pennation 0.3 rad and `curves` set, so the tendon force is the fibre force times the cosine of the pennation angle.

<!-- example: natsci/reference/muscle/isometric_equilibrium_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
  mus::Params p{.pennation_at_optimal = 0.3};
  p.curves = ml::curves();
  const auto e = mus::isometric_equilibrium(pluss::make_series({0.8}), pluss::make_series({0.3}), p);
  out.writeln("force =", e.force.items<double>(), " normalised tendon force =", e.norm_tendon_force.items<double>(), " fibre length =", e.norm_fiber_length.items<double>());
}
```

Output

```text
force = [760.9177]  normalised tendon force = [0.7609]  fibre length = [0.9654]
```
<!-- /example -->

### Example 4

An activation outside the range is rejected.

<!-- example: natsci/reference/muscle/isometric_equilibrium_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    mus::isometric_equilibrium(pluss::make_series({1.5}), pluss::make_series({0.3}), mus::Params{});
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: isometric_equilibrium: activation must lie between 0 and 1
```
<!-- /example -->

## See Also

- [`mus::simulate`](simulate.md) moves between such equilibria.
- [`ml::curves`](../millard/curves.md) provides the smooth curves.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="activation_rate.html">
    <span class="label">Previous</span>
    <span class="title">activation_rate</span>
  </a>
  <a class="next-link" href="simulate.html">
    <span class="label">Next</span>
    <span class="title">simulate</span>
  </a>
</div>
<!-- apiref:nav:end -->
