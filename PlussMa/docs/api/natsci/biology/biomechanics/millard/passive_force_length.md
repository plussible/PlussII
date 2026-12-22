# `ml::passive_force_length`

[Back to Smooth muscle curves](../millard.md)

The smooth passive force-length curve of a muscle fibre.

## Signature

```cpp
bz::Curve ml::passive_force_length(
    const ml::PassiveParams& q = {});
```

## What It Does

The force that stretching a relaxed fibre produces, in units of the maximum isometric force, against normalised fibre length `l`. It is 0 at `l = 1 + strain_at_zero_force`, begins with the shallow slope `low_force_stiffness`, and reaches 1 at `l = 1 + strain_at_one_force` with slope `stiffness_at_one_force`; beyond that it continues linearly. Two quintic Bezier pieces make it smooth. The result is a curve value.

`ml::PassiveParams` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `strain_at_zero_force` | `double` | 0 | Fibre strain where passive force begins: the slack length of the fibre. |
| `strain_at_one_force` | `double` | 0.7 | Fibre strain at which the passive force equals the maximum isometric force. Lower it for a stiffer muscle. |
| `low_force_stiffness` | `double` | 0.2 | Slope of the first, toe region. |
| `stiffness_at_one_force` | `double` | -1 | Slope at unit force; a negative value selects `2 / (strain_at_one_force - strain_at_zero_force)`. |
| `curviness` | `double` | 0.75 | Corner rounding, 0 to 1. |

## Parameters

`q`
: The shape parameters, see above.

## Returns

`bz::Curve` (`pluss::subsp::math::bezier::Curve`) with fields `segments` (the smooth pieces), `slope_below` and `slope_above` (the straight-line slopes continued beyond the two ends). Evaluate it with `bz::value(curve, x)`, `bz::evaluate(curve, x)` (value, slope and curvature) and `bz::inverse(curve, y)`.

## Errors

None are raised.

## Practical Examples

### Example 1

The default curve: no force at the slack length 1, unit force at `1 + 0.7`, and the slope there `2 / 0.7`.

<!-- example: natsci/reference/millard/passive_force_length_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::passive_force_length();
  const auto x = pluss::make_series({0.9, 1.0, 1.35, 1.7, 1.9});
  out.writeln("length =", x.items<double>());
  out.writeln("force  =", bz::value(curve, x).items<double>());
  out.writeln("slope at unit force =", bz::evaluate(curve, pluss::make_series({1.7})).slope.items<double>(), " expected", 2.0 / 0.7);
}
```

Output

```text
length = [0.9000, 1.0000, 1.3500, 1.7000, 1.9000]
force  = [0.0000, 0.0000, 0.1872, 1.0000, 1.5714]
slope at unit force = [2.8571]  expected 2.8571
```
<!-- /example -->

### Example 2

A stiffer muscle: unit force at strain 0.5 instead of 0.7 shifts the curve to shorter lengths.

<!-- example: natsci/reference/millard/passive_force_length_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto x = pluss::make_series({1.0, 1.2, 1.4, 1.5, 1.7});
  out.writeln("default =", bz::value(ml::passive_force_length(), x).items<double>());
  out.writeln("stiffer =", bz::value(ml::passive_force_length({.strain_at_one_force = 0.5}), x).items<double>());
}
```

Output

```text
default = [0.0000, 0.0497, 0.2629, 0.4603, 1.0000]
stiffer = [0.0000, 0.0970, 0.6083, 1.0000, 1.8000]
```
<!-- /example -->

### Example 3

Setting the slope at unit force explicitly, and a fibre that is slack until strain 0.1: force is exactly zero up to there.

<!-- example: natsci/reference/millard/passive_force_length_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::passive_force_length({.strain_at_zero_force = 0.1, .strain_at_one_force = 0.7, .stiffness_at_one_force = 3.5});
  const auto x = pluss::make_series({1.0, 1.1, 1.3, 1.7});
  out.writeln("length =", x.items<double>());
  out.writeln("force  =", bz::value(curve, x).items<double>());
  out.writeln("slope at unit force =", bz::evaluate(curve, pluss::make_series({1.7})).slope.items<double>());
}
```

Output

```text
length = [1.0000, 1.1000, 1.3000, 1.7000]
force  = [0.0000, 0.0000, 0.0606, 1.0000]
slope at unit force = [3.5000]
```
<!-- /example -->

## See Also

- [`ml::curves`](curves.md) uses it.
- [`muscle::passive_force_length`](../muscle/passive_force_length.md) is the closed-form alternative.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="force_velocity.html">
    <span class="label">Previous</span>
    <span class="title">force_velocity</span>
  </a>
  <a class="next-link" href="tendon_force_length.html">
    <span class="label">Next</span>
    <span class="title">tendon_force_length</span>
  </a>
</div>
<!-- apiref:nav:end -->
