# `hemo::windkessel2_impedance`

[Back to Haemodynamics](../hemodynamics.md)

The input impedance of a two-element Windkessel at angular frequencies `omega`.

## Signature

```cpp
hemo::Complex hemo::windkessel2_impedance(
    const pluss::Series& omega,
    const Coeff& resistance,
    const Coeff& compliance);
```

## What It Does

A two-element Windkessel represents the arterial tree as a resistance `R` in parallel with a compliance `C`: `C dP/dt = Q - P/R`. Driven by a flow oscillating at angular frequency `w`, the ratio of pressure to flow amplitude is the complex impedance

```{math}
Z(\omega) = \frac{R}{1 + i\,\omega R C}.
```

At zero frequency the impedance is the resistance `R`; as the frequency rises the compliance shunts the flow and the magnitude falls, with a phase lag that approaches 90 degrees. Use it to compare a model with a measured input impedance, or as the load for a pulsatile flow.

## Parameters

`omega`
: Angular frequencies in rad/s (`2 pi f`). Any shape; the result has the same shape.

`resistance`
: Peripheral resistance `R`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`compliance`
: Arterial compliance `C`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

## Returns

A `hemo::Complex` with two `Series` fields shaped like `omega`:

| Field | Type | Meaning |
|---|---|---|
| `re` | `Series` | Real part of `Z`. |
| `im` | `Series` | Imaginary part of `Z` (negative: pressure lags flow). |

The result also provides `abs()` for the magnitude and `arg()` for the phase in radians.

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

Magnitude and phase at five frequencies for `R = 1`, `C = 1`: the magnitude falls from `R` and the phase tends to -90 degrees.

<!-- example: natsci/reference/hemodynamics/windkessel2_impedance_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto omega = pluss::make_series({0.0, 0.5, 1.0, 2.0, 100.0});
  const auto z = hemo::windkessel2_impedance(omega, 1.0, 1.0);
  out.writeln("omega =", omega.items<double>());
  out.writeln("|Z|   =", z.abs().items<double>());
  out.writeln("phase =", z.arg().mul(180.0 / std::numbers::pi).items<double>(), "deg");
}
```

Output

```text
omega = [0.000000, 0.500000, 1.000000, 2.000000, 100.000000]
|Z|   = [1.000000, 0.894427, 0.707107, 0.447214, 0.010000]
phase = [0.000000, -26.565051, -45.000000, -63.434949, -89.427061] deg
```
<!-- /example -->

### Example 2

At the corner frequency `1 / (R C)` the magnitude is `R / sqrt(2)` and the phase is -45 degrees.

<!-- example: natsci/reference/hemodynamics/windkessel2_impedance_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double r = 1.2, c = 0.8;
  const auto z = hemo::windkessel2_impedance(pluss::make_series({1.0 / (r * c)}), r, c);
  out.writeln("|Z|   =", z.abs().items<double>(), " R / sqrt(2) =", r / std::sqrt(2.0));
  out.writeln("phase =", z.arg().items<double>(), " -pi/4 =", -std::numbers::pi / 4.0);
}
```

Output

```text
|Z|   = [0.848528]  R / sqrt(2) = 0.848528
phase = [-0.785398]  -pi/4 = -0.785398
```
<!-- /example -->

### Example 3

Resistance and compliance given as `Series` give each lane its own load; here three vascular beds at one heart rate (`omega = 2 pi 1.2`).

<!-- example: natsci/reference/hemodynamics/windkessel2_impedance_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto omega = pluss::make_series({7.5398, 7.5398, 7.5398});
  const auto r = pluss::make_series({0.8, 1.0, 1.4});
  const auto c = pluss::make_series({2.0, 1.5, 0.6});
  const auto z = hemo::windkessel2_impedance(omega, r, c);
  out.writeln("R    =", r.items<double>());
  out.writeln("C    =", c.items<double>());
  out.writeln("Re Z =", z.re.items<double>());
  out.writeln("Im Z =", z.im.items<double>());
  out.writeln("|Z|  =", z.abs().items<double>());
}
```

Output

```text
R    = [0.8000, 1.0000, 1.4000]
C    = [2.0000, 1.5000, 0.6000]
Re Z = [0.0055, 0.0078, 0.0341]
Im Z = [-0.0659, -0.0877, -0.2157]
|Z|  = [0.0661, 0.0881, 0.2183]
```
<!-- /example -->

## See Also

- [`hemo::windkessel3_impedance`](windkessel3_impedance.md) adds a characteristic impedance in series.
- [`hemo::windkessel_capacitor_step`](windkessel_capacitor_step.md) advances the same model in time.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="windkessel3_impedance.html">
    <span class="label">Next</span>
    <span class="title">windkessel3_impedance</span>
  </a>
</div>
<!-- apiref:nav:end -->
