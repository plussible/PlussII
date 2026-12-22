# `hemo::moens_korteweg`

[Back to Haemodynamics](../hemodynamics.md)

The pulse-wave speed of a thin elastic tube.

## Signature

```cpp
pluss::Series hemo::moens_korteweg(
    const Coeff& young,
    const Coeff& thickness,
    const Coeff& density,
    const pluss::Series& radius);
```

## What It Does

Pressure pulses travel along an elastic artery at

```{math}
c_0 = \sqrt{\frac{E\,h}{2\,\rho\,R}},
```

with wall Young's modulus `E`, wall thickness `h`, blood density `rho` and lumen radius `R`. The speed rises with wall stiffness, which is why pulse-wave velocity is used as a marker of arterial stiffening, and falls with radius. The formula assumes a thin wall (`h << R`).

## Parameters

`young`
: Young's modulus `E` of the wall. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`thickness`
: Wall thickness `h`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`density`
: Fluid density `rho`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`radius`
: Lumen radius `R`, any shape.

## Returns

A `Series` shaped like `radius` holding `sqrt(E h / (2 rho R))`, in metres per second for SI inputs.

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

A typical aorta in SI units: `E = 0.4 MPa`, `h = 1.5 mm`, `rho = 1060`, `R = 12.5 mm`.

<!-- example: natsci/reference/hemodynamics/moens_korteweg_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto c = hemo::moens_korteweg(0.4e6, 1.5e-3, 1060.0, pluss::make_series({12.5e-3}));
  out.writeln("c0 =", c.items<double>(), "m/s");
}
```

Output

```text
c0 = [4.758] m/s
```
<!-- /example -->

### Example 2

Stiffening: the speed is proportional to the square root of the modulus, so a fourfold stiffer wall doubles it.

<!-- example: natsci/reference/hemodynamics/moens_korteweg_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto e = pluss::make_series({0.2e6, 0.4e6, 0.8e6, 1.6e6});
  const auto c = hemo::moens_korteweg(e, 1.5e-3, 1060.0, e.mul(0.0).add(12.5e-3));
  out.writeln("E (Pa)     =", e.items<double>());
  out.writeln("c0 (m/s)   =", c.items<double>());
  out.writeln("c0 / c0(1) =", c.div(c.select(0, 0)).items<double>());
}
```

Output

```text
E (Pa)     = [200000.0000, 400000.0000, 800000.0000, 1600000.0000]
c0 (m/s)   = [3.3646, 4.7583, 6.7293, 9.5166]
c0 / c0(1) = [1.0000, 1.4142, 2.0000, 2.8284]
```
<!-- /example -->

### Example 3

Along the arterial tree: radius, thickness and modulus each change, giving a faster pulse in the narrower, stiffer vessels.

<!-- example: natsci/reference/hemodynamics/moens_korteweg_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto radius = pluss::make_series({12.5e-3, 4.0e-3, 1.5e-3});
  const auto h = pluss::make_series({1.5e-3, 0.8e-3, 0.4e-3});
  const auto e = pluss::make_series({0.4e6, 0.9e6, 1.5e6});
  out.writeln("R (mm)   =", radius.mul(1e3).items<double>());
  out.writeln("c0 (m/s) =", hemo::moens_korteweg(e, h, 1060.0, radius).items<double>());
}
```

Output

```text
R (mm)   = [12.500, 4.000, 1.500]
c0 (m/s) = [4.758, 9.214, 13.736]
```
<!-- /example -->

## See Also

- [`hemo::bramwell_hill`](bramwell_hill.md) gives the speed from a measured area-pressure relation instead of wall properties.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bessel_j01.html">
    <span class="label">Previous</span>
    <span class="title">bessel_j01</span>
  </a>
  <a class="next-link" href="bramwell_hill.html">
    <span class="label">Next</span>
    <span class="title">bramwell_hill</span>
  </a>
</div>
<!-- apiref:nav:end -->
