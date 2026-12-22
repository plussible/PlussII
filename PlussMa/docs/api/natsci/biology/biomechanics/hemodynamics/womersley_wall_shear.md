# `hemo::womersley_wall_shear`

[Back to Haemodynamics](../hemodynamics.md)

The complex wall shear stress amplitude in Womersley flow.

## Signature

```cpp
hemo::Complex hemo::womersley_wall_shear(
    const pluss::Series& radius,
    const pluss::Series& alpha,
    const pluss::Series& omega,
    const Coeff& density,
    const Coeff& viscosity,
    const pluss::Series& gradient);
```

## What It Does

The shear stress the fluid exerts on the tube wall, `tau_w = -mu du/dr` at `r = R`, has complex amplitude

```{math}
\tau_w = \frac{i\,\mu\,A\,\Lambda\,J_1(\Lambda)}{\rho\,\omega\,R\,J_0(\Lambda)}.
```

At low `alpha` it is the steady value `A R / 2` and in phase with the gradient. For a fixed pressure-gradient amplitude the magnitude then falls as `alpha` grows, because inertia limits the flow, and the shear lags the gradient by up to 45 degrees. Wall shear is the stress that endothelial cells respond to.

## Parameters

`radius`
: Tube radius `R`.

`alpha`
: Womersley number.

`omega`
: Angular frequency in rad/s.

`density`
: Fluid density `rho`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`viscosity`
: Dynamic viscosity `mu`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with. It must be consistent with `alpha`, `omega` and `density`.

`gradient`
: Pressure-gradient amplitude `A`.

## Returns

A `hemo::Complex` with fields `re` and `im`: the complex wall shear stress amplitude.

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

The low-frequency limit: `alpha = 0.05` gives the steady value `A R / 2`.

<!-- example: natsci/reference/hemodynamics/womersley_wall_shear_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const double rho = 1000.0, mu = 1.0e-3, r = 0.005, a = 10.0;
  const double omega = 0.05 * 0.05 * mu / (rho * r * r);  // alpha = 0.05
  const auto tau = hemo::womersley_wall_shear(pluss::make_series({r}), pluss::make_series({0.05}), pluss::make_series({omega}), rho, mu, pluss::make_series({a}));
  out.writeln("Re tau_w =", tau.re.items<double>(), " A R / 2 =", a * r / 2.0);
  out.writeln("Im tau_w =", tau.im.items<double>());
}
```

Output

```text
Re tau_w = [0.02500000]  A R / 2 = 0.02500000
Im tau_w = [-0.00000781]
```
<!-- /example -->

### Example 2

Magnitude and phase against the Womersley number for a gradient of 1, in units where `R = rho = mu = 1`: the magnitude falls from `A R / 2 = 0.5` and the lag grows towards 45 degrees.

<!-- example: natsci/reference/hemodynamics/womersley_wall_shear_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto alpha = pluss::make_series({0.5, 1.0, 2.0, 4.0, 8.0});
  const auto ones = alpha.mul(0.0).add(1.0);
  const auto tau = hemo::womersley_wall_shear(ones, alpha, alpha.square(), 1.0, 1.0, ones);  // R = rho = mu = 1: omega = alpha^2
  out.writeln("alpha    =", alpha.items<double>());
  out.writeln("|tau_w|  =", tau.abs().items<double>());
  out.writeln("phase    =", tau.arg().mul(180.0 / std::numbers::pi).items<double>(), "deg");
}
```

Output

```text
alpha    = [0.50000, 1.00000, 2.00000, 4.00000, 8.00000]
|tau_w|  = [0.49959, 0.49364, 0.42358, 0.23065, 0.11965]
phase    = [-1.78904, -7.07044, -24.02396, -39.28621, -42.22746] deg
```
<!-- /example -->

### Example 3

Blood in an aorta at three heart rates: the wall shear amplitude for a gradient of 40 Pa/m.

<!-- example: natsci/reference/hemodynamics/womersley_wall_shear_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double rho = 1060.0, mu = 3.5e-3, r = 0.0125;
  const auto omega = pluss::make_series({0.8, 1.2, 2.0}).mul(2.0 * std::numbers::pi);
  const auto radius = omega.mul(0.0).add(r);
  const auto alpha = hemo::womersley_number(radius, omega, rho, mu);
  const auto tau = hemo::womersley_wall_shear(radius, alpha, omega, rho, mu, omega.mul(0.0).add(40.0));
  out.writeln("omega    =", omega.items<double>());
  out.writeln("alpha    =", alpha.items<double>());
  out.writeln("|tau_w|  =", tau.abs().items<double>(), "Pa");
}
```

Output

```text
omega    = [5.0265, 7.5398, 12.5664]
alpha    = [15.4228, 18.8890, 24.3856]
|tau_w|  = [0.0317, 0.0260, 0.0202] Pa
```
<!-- /example -->

## See Also

- [`hemo::womersley_flow`](womersley_flow.md) is the flow this stress balances.
- [`hemo::womersley_velocity`](womersley_velocity.md) gives the profile whose wall slope this is.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="womersley_velocity.html">
    <span class="label">Previous</span>
    <span class="title">womersley_velocity</span>
  </a>
  <a class="next-link" href="bessel_j01.html">
    <span class="label">Next</span>
    <span class="title">bessel_j01</span>
  </a>
</div>
<!-- apiref:nav:end -->
