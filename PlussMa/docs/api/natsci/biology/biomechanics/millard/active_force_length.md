# `ml::active_force_length`

[Back to Smooth muscle curves](../millard.md)

The smooth active force-length curve of a muscle fibre.

## Signature

```cpp
bz::Curve ml::active_force_length(
    const ml::ActiveParams& q = {});
```

## What It Does

Builds the curve of how much active force a fibre can produce at each length, as a chain of smooth quintic Bezier pieces with continuous value, slope and curvature: it rises from the shortest working length, becomes shallower towards the optimum, equals 1 at the optimal length `1` and falls on the long side to the working-range end. Outside the working range the curve continues at the value `minimum_value` (the stated end slopes are 0). The result is a curve value, to be evaluated with the Bezier functions; [`ml::curves`](curves.md) packages it with the other three curves for the muscle functions.

`ml::ActiveParams` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `min_length` | `double` | 0.4441 | Normalised fibre length where the active force starts: shorter fibres give only `minimum_value`. Raise it for a muscle that cannot shorten as far. |
| `transition_length` | `double` | 0.73 | Length where the ascending limb changes from steep to shallow. |
| `max_length` | `double` | 1.8123 | Length beyond which the active force is back at `minimum_value`. Lower it for a muscle with a narrower working range. |
| `shallow_slope` | `double` | 0.8616 | Slope of the shallow ascending limb. |
| `minimum_value` | `double` | 0.1 | Active force outside the working range. |
| `curviness` | `double` | 1 | Between 0 (nearly straight segments with sharp corners) and 1 (smooth rounded corners). |

## Parameters

`q`
: The shape parameters, see above. The defaults are the standard human muscle curve.

## Returns

`bz::Curve` (`pluss::subsp::math::bezier::Curve`) with fields `segments` (the smooth pieces), `slope_below` and `slope_above` (the straight-line slopes continued beyond the two ends). Evaluate it with `bz::value(curve, x)`, `bz::evaluate(curve, x)` (value, slope and curvature) and `bz::inverse(curve, y)`.

## Errors

None are raised.

## Practical Examples

### Example 1

The default curve at its key points: 1 at the optimal length, `minimum_value` at both ends of the working range, and the value at the transition length, which is just below the corner of the construction because corners are rounded.

<!-- example: natsci/reference/millard/active_force_length_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto curve = ml::active_force_length();
  const auto x = pluss::make_series({0.4441, 0.73, 1.0, 1.8123});
  out.writeln("length =", x.items<double>());
  out.writeln("value  =", bz::value(curve, x).items<double>());
}
```

Output

```text
length = [0.4441, 0.7300, 1.0000, 1.8123]
value  = [0.1000, 0.8063, 1.0000, 0.1000]
```
<!-- /example -->

### Example 2

A narrower working range: lowering `max_length` and raising `min_length` makes the curve return to `minimum_value` sooner, and the value is flat outside.

<!-- example: natsci/reference/millard/active_force_length_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace bz = pluss::subsp::math::bezier;
  const auto x = pluss::make_series({0.3, 0.6, 1.0, 1.4, 1.7, 2.5});
  out.writeln("length  =", x.items<double>());
  out.writeln("default =", bz::value(ml::active_force_length(), x).items<double>());
  out.writeln("narrow  =", bz::value(ml::active_force_length({.min_length = 0.6, .max_length = 1.5}), x).items<double>());
}
```

Output

```text
length  = [0.3000, 0.6000, 1.0000, 1.4000, 1.7000, 2.5000]
default = [0.1000, 0.4511, 1.0000, 0.5437, 0.1327, 0.1000]
narrow  = [0.1000, 0.1000, 1.0000, 0.1907, 0.1000, 0.1000]
```
<!-- /example -->

### Example 3

The analytic slope against a central difference, and the effect of `curviness`: a curve with low curviness is closer to its straight segments near the corners.

<!-- example: natsci/reference/millard/active_force_length_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace bz = pluss::subsp::math::bezier;
  const auto x = pluss::make_series({0.6, 0.85, 1.2, 1.6});
  const double h = 1e-5;
  const auto smooth = ml::active_force_length();
  const auto numeric = bz::value(smooth, x.add(h)).sub(bz::value(smooth, x.sub(h))).div(2.0 * h);
  out.writeln("slope difference from central difference =", bz::evaluate(smooth, x).slope.sub(numeric).abs().items<double>());
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto near = pluss::make_series({0.70, 0.73, 0.76});
  out.writeln("curviness 1 =", bz::value(smooth, near).items<double>());
  out.writeln("curviness 0 =", bz::value(ml::active_force_length({.curviness = 0.0}), near).items<double>());
}
```

Output

```text
slope difference from central difference = [6.74e-10, 5.69e-11, 1.02e-10, 1.50e-10]
curviness 1 = [0.7670, 0.8063, 0.8353]
curviness 0 = [0.6439, 0.7032, 0.7620]
```
<!-- /example -->

## See Also

- [`ml::curves`](curves.md) uses it.
- [`muscle::active_force_length`](../muscle/active_force_length.md) is the closed-form alternative.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="force_velocity.html">
    <span class="label">Next</span>
    <span class="title">force_velocity</span>
  </a>
</div>
<!-- apiref:nav:end -->
