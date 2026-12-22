# `hemo::womersley_number`

[Back to Haemodynamics](../hemodynamics.md)

The Womersley number: the ratio of unsteady inertia to viscous forces in oscillating tube flow.

## Signature

```cpp
pluss::Series hemo::womersley_number(
    const pluss::Series& radius,
    const pluss::Series& omega,
    const Coeff& density,
    const Coeff& viscosity);
```

## What It Does

```{math}
\alpha = R\sqrt{\frac{\omega\,\rho}{\mu}}.
```

For `alpha` well below 1 the flow follows the pressure gradient instantly and the profile is the parabola of steady flow; for `alpha` above about 3 inertia dominates, the profile flattens in the core and flow lags the gradient. The result is the `alpha` argument of the other Womersley functions.

## Parameters

`radius`
: Tube radius `R`, any shape.

`omega`
: Angular frequency in rad/s; broadcast against `radius`.

`density`
: Fluid density `rho`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`viscosity`
: Dynamic viscosity `mu`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

## Returns

A `Series` holding `radius * sqrt(omega rho / mu)` for every element.

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

Blood (density 1060 kg/m^3, viscosity 3.5e-3 Pa s) at a heart rate of 72 per minute in an aorta of radius 12.5 mm.

<!-- example: natsci/reference/hemodynamics/womersley_number_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double omega = 2.0 * std::numbers::pi * 72.0 / 60.0;
  const auto alpha = hemo::womersley_number(pluss::make_series({12.5e-3}), pluss::make_series({omega}), 1060.0, 3.5e-3);
  out.writeln("omega =", omega, "rad/s  alpha =", alpha.items<double>());
}
```

Output

```text
omega = 7.5398 rad/s  alpha = [18.8890]
```
<!-- /example -->

### Example 2

The number falls with vessel size: aorta, a large artery, an arteriole and a capillary at the same heart rate.

<!-- example: natsci/reference/hemodynamics/womersley_number_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto radius = pluss::make_series({12.5e-3, 2.0e-3, 0.1e-3, 0.004e-3});
  const auto omega = radius.mul(0.0).add(2.0 * std::numbers::pi * 1.2);
  out.writeln("radius (mm) =", radius.mul(1e3).items<double>());
  out.writeln("alpha       =", hemo::womersley_number(radius, omega, 1060.0, 3.5e-3).items<double>());
}
```

Output

```text
radius (mm) = [12.5000, 2.0000, 0.1000, 0.0040]
alpha       = [18.8890, 3.0222, 0.1511, 0.0060]
```
<!-- /example -->

### Example 3

The number grows as the square root of frequency: quadrupling the frequency doubles it.

<!-- example: natsci/reference/hemodynamics/womersley_number_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto omega = pluss::make_series({1.0, 4.0, 16.0});
  const auto alpha = hemo::womersley_number(omega.mul(0.0).add(0.01), omega, 1060.0, 3.5e-3);
  out.writeln("omega         =", omega.items<double>());
  out.writeln("alpha         =", alpha.items<double>());
  out.writeln("alpha / alpha(1) =", alpha.div(alpha.select(0, 0)).items<double>());
}
```

Output

```text
omega         = [1.0000, 4.0000, 16.0000]
alpha         = [5.5032, 11.0065, 22.0130]
alpha / alpha(1) = [1.0000, 2.0000, 4.0000]
```
<!-- /example -->

## See Also

- [`hemo::womersley_flow`](womersley_flow.md), [`hemo::womersley_velocity`](womersley_velocity.md) and [`hemo::womersley_wall_shear`](womersley_wall_shear.md) take this number as `alpha`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="poiseuille_resistance.html">
    <span class="label">Previous</span>
    <span class="title">poiseuille_resistance</span>
  </a>
  <a class="next-link" href="womersley_flow.html">
    <span class="label">Next</span>
    <span class="title">womersley_flow</span>
  </a>
</div>
<!-- apiref:nav:end -->
