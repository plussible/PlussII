# `hemo::poiseuille_resistance`

[Back to Haemodynamics](../hemodynamics.md)

The hydraulic resistance of a straight rigid tube to steady viscous flow.

## Signature

```cpp
pluss::Series hemo::poiseuille_resistance(
    const Coeff& viscosity,
    const Coeff& length,
    const pluss::Series& radius);
```

## What It Does

Steady laminar flow of a viscous fluid through a straight tube drops pressure in proportion to flow, with resistance

```{math}
R = \frac{8\,\mu\,L}{\pi\,r^{4}}.
```

The fourth power of the radius is the physiological point: halving a vessel's radius multiplies its resistance by sixteen. The units follow the inputs: pressure per volumetric flow when `mu` is a viscosity (Pa s), `L` a length and `r` a radius in consistent units.

## Parameters

`viscosity`
: Dynamic viscosity `mu`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`length`
: Tube length `L`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`radius`
: Tube radius `r`, positive. Any shape; the result has the same shape.

## Returns

A `Series` shaped like `radius` holding `8 mu L / (pi r^4)`.

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

A 0.1 m arteriole-scale tube in SI units: viscosity 3.5e-3 Pa s, radius 1 mm.

<!-- example: natsci/reference/hemodynamics/poiseuille_resistance_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(6));
  const auto r = hemo::poiseuille_resistance(3.5e-3, 0.1, pluss::make_series({1.0e-3}));
  out.writeln("R =", r.items<double>(), "Pa s / m^3");
}
```

Output

```text
R = [8.912677e+08] Pa s / m^3
```
<!-- /example -->

### Example 2

The fourth-power law: each halving of the radius multiplies the resistance by 16.

<!-- example: natsci/reference/hemodynamics/poiseuille_resistance_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto radius = pluss::make_series({4.0e-3, 2.0e-3, 1.0e-3, 0.5e-3});
  const auto r = hemo::poiseuille_resistance(3.5e-3, 0.1, radius);
  out.writeln("radius (mm)    =", radius.mul(1e3).items<double>());
  out.writeln("R / R(4 mm)    =", r.div(r.select(0, 0)).items<double>());
}
```

Output

```text
radius (mm)    = [4.0000, 2.0000, 1.0000, 0.5000]
R / R(4 mm)    = [1.0000, 16.0000, 256.0000, 4096.0000]
```
<!-- /example -->

### Example 3

Viscosity and length may each be a `Series` with one value per lane, here three fluids and tube lengths.

<!-- example: natsci/reference/hemodynamics/poiseuille_resistance_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(4));
  const auto radius = pluss::make_series({1.0e-3, 1.0e-3, 1.0e-3});
  const auto mu = pluss::make_series({1.0e-3, 3.5e-3, 1.0e-2});
  const auto length = pluss::make_series({0.1, 0.1, 0.2});
  out.writeln("mu     =", mu.items<double>());
  out.writeln("L      =", length.items<double>());
  out.writeln("R      =", hemo::poiseuille_resistance(mu, length, radius).items<double>());
}
```

Output

```text
mu     = [1.0000e-03, 3.5000e-03, 1.0000e-02]
L      = [1.0000e-01, 1.0000e-01, 2.0000e-01]
R      = [2.5465e+08, 8.9127e+08, 5.0930e+09]
```
<!-- /example -->

## See Also

- [`hemo::womersley_flow`](womersley_flow.md) gives the pulsatile flow that reduces to Poiseuille flow at low frequency.
- [`hemo::windkessel2_impedance`](windkessel2_impedance.md) uses a resistance like this as its load.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="windkessel_capacitor_step.html">
    <span class="label">Previous</span>
    <span class="title">windkessel_capacitor_step</span>
  </a>
  <a class="next-link" href="womersley_number.html">
    <span class="label">Next</span>
    <span class="title">womersley_number</span>
  </a>
</div>
<!-- apiref:nav:end -->
