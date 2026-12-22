# `ml::tendon_force_length`

[Back to Smooth muscle curves](../millard.md)

The smooth tendon force-length curve.

## Signature

```cpp
bz::Curve ml::tendon_force_length(
    const ml::TendonParams& q = {});
```

## What It Does

The force carried by a tendon, in units of the maximum isometric force, against its normalised length (length over slack length). It is 0 at length 1, curves upwards through a toe region, and reaches 1 at length `1 + strain_at_one_force` with slope `stiffness_at_one_force`, continuing linearly beyond. The inverse of this curve, tendon length from force, is what the muscle equilibrium solves. The result is a curve value.

`ml::TendonParams` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `strain_at_one_force` | `double` | 0.049 | Tendon strain at the maximum isometric force. Raise it for a more compliant tendon. |
| `stiffness_at_one_force` | `double` | -1 | Slope at unit force; a negative value selects `1.375 / strain_at_one_force`. |
| `force_at_toe_end` | `double` | 2/3 | Normalised force where the toe region ends and the curve becomes nearly linear. |
| `curviness` | `double` | 0.5 | Corner rounding, 0 to 1. |

## Parameters

`q`
: The shape parameters, see above.

## Returns

`bz::Curve` (`pluss::subsp::math::bezier::Curve`) with fields `segments` (the smooth pieces), `slope_below` and `slope_above` (the straight-line slopes continued beyond the two ends). Evaluate it with `bz::value(curve, x)`, `bz::evaluate(curve, x)` (value, slope and curvature) and `bz::inverse(curve, y)`.

## Errors

None are raised.

## Practical Examples

### Example 1

The default tendon: about zero force just above its slack length, 1 at 4.9% strain, and the stiffness there `1.375 / 0.049`.

<!-- example: natsci/reference/millard/tendon_force_length_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::tendon_force_length();
  const auto x = pluss::make_series({0.98, 1.002, 1.02, 1.035, 1.049, 1.07});
  out.writeln("length =", x.items<double>());
  out.writeln("force  =", bz::value(curve, x).items<double>());
  out.writeln("slope at unit force =", bz::evaluate(curve, pluss::make_series({1.049})).slope.items<double>(), " expected", 1.375 / 0.049);
}
```

Output

```text
length = [0.9800, 1.0020, 1.0200, 1.0350, 1.0490, 1.0700]
force  = [0.0000, 0.0073, 0.2609, 0.6075, 1.0000, 1.5893]
slope at unit force = [28.0612]  expected 28.0612
```
<!-- /example -->

### Example 2

A more compliant tendon: unit force at 8% strain.

<!-- example: natsci/reference/millard/tendon_force_length_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto x = pluss::make_series({1.005, 1.02, 1.04, 1.06, 1.08});
  out.writeln("default   =", bz::value(ml::tendon_force_length(), x).items<double>());
  out.writeln("compliant =", bz::value(ml::tendon_force_length({.strain_at_one_force = 0.08}), x).items<double>());
}
```

Output

```text
default   = [0.0376, 0.2609, 0.7474, 1.3087, 1.8699]
compliant = [0.0169, 0.1324, 0.3548, 0.6563, 1.0000]
```
<!-- /example -->

### Example 3

The inverse: the length at which the tendon carries a given force, for five forces. A longer toe region (`force_at_toe_end` of 0.9) lowers the lengths at small forces and leaves the length at unit force unchanged.

<!-- example: natsci/reference/millard/tendon_force_length_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  namespace bz = pluss::subsp::math::bezier;
  const auto f = pluss::make_series({0.0, 0.2, 0.5, 1.0, 1.5});
  out.writeln("force          =", f.items<double>());
  out.writeln("length default =", bz::inverse(ml::tendon_force_length(), f).items<double>());
  out.writeln("length longer toe =", bz::inverse(ml::tendon_force_length({.force_at_toe_end = 0.9}), f).items<double>());
}
```

Output

```text
force          = [0.00000, 0.20000, 0.50000, 1.00000, 1.50000]
length default = [1.00000, 1.01660, 1.03086, 1.04900, 1.06682]
length longer toe = [1.00000, 1.01559, 1.02995, 1.04900, 1.06682]
```
<!-- /example -->

## See Also

- [`ml::curves`](curves.md) uses it with its inverse and slope.
- [`muscle::tendon_force_length`](../muscle/tendon_force_length.md) is the closed-form alternative.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="passive_force_length.html">
    <span class="label">Previous</span>
    <span class="title">passive_force_length</span>
  </a>
  <a class="next-link" href="curves.html">
    <span class="label">Next</span>
    <span class="title">curves</span>
  </a>
</div>
<!-- apiref:nav:end -->
