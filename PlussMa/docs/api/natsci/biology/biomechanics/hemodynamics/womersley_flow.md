# `hemo::womersley_flow`

[Back to Haemodynamics](../hemodynamics.md)

The complex flow amplitude of Womersley oscillating flow in a rigid tube.

## Signature

```cpp
hemo::Complex hemo::womersley_flow(
    const pluss::Series& radius,
    const pluss::Series& alpha,
    const pluss::Series& omega,
    const Coeff& density,
    const pluss::Series& gradient);
```

## What It Does

A pressure gradient `-dp/dz = A e^{i w t}` drives flow in a rigid tube of radius `R`. With `alpha = R sqrt(w rho / mu)` and `Lambda = i^{3/2} alpha`, the volumetric flow has complex amplitude

```{math}
Q = \frac{\pi R^{2} A}{i\,\rho\,\omega}\left[1 - \frac{2\,J_1(\Lambda)}{\Lambda\,J_0(\Lambda)}\right],
```

where `J0` and `J1` are Bessel functions of complex argument. The real flow is `Re(Q e^{i w t})`: its magnitude is `|Q|` and its phase relative to the gradient is the argument of `Q`. At low `alpha` the flow tends to the steady Poiseuille value `pi R^4 A / (8 mu)`, in phase with the gradient. At high `alpha` inertia limits the flow to `pi R^2 A / (rho omega)`, and it lags the gradient by up to 90 degrees. With `R`, `rho`, `omega` and `A` fixed, raising `alpha` means lowering the viscosity: the amplitude first grows as `alpha^2`, then saturates at the inertial value.

## Parameters

`radius`
: Tube radius `R`.

`alpha`
: Womersley number, from `hemo::womersley_number`.

`omega`
: Angular frequency in rad/s.

`density`
: Fluid density `rho`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`gradient`
: Amplitude `A` of the pressure gradient (pressure per length). All the `Series` arguments broadcast against each other.

## Returns

A `hemo::Complex` with fields `re` and `im`: the complex flow amplitude (volume per time).

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

The low-frequency limit: at `alpha = 0.1` the flow agrees with the Poiseuille value `pi R^2 A alpha^2 / (8 rho omega)` to about five digits (the difference is of order `alpha^2`), and its imaginary part is negligible.

<!-- example: natsci/reference/hemodynamics/womersley_flow_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(6));
  const double rho = 1060.0, r = 0.01, omega = 1.0, alpha = 0.1, a = 1.0;
  const auto q = hemo::womersley_flow(pluss::make_series({r}), pluss::make_series({alpha}), pluss::make_series({omega}), rho, pluss::make_series({a}));
  out.writeln("Re Q =", q.re.items<double>());
  out.writeln("Im Q =", q.im.items<double>());
  out.writeln("Poiseuille value =", std::numbers::pi * r * r * a * alpha * alpha / (8.0 * rho * omega));
}
```

Output

```text
Re Q = [3.704698e-10]
Im Q = [-6.174496e-13]
Poiseuille value = 3.704708e-10
```
<!-- /example -->

### Example 2

A sweep over the Womersley number with `R = rho = omega = A = 1` (so the viscosity falls as `alpha` grows): the amplitude rises towards the inertial limit `pi` and the phase lag grows towards 90 degrees.

<!-- example: natsci/reference/hemodynamics/womersley_flow_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto alpha = pluss::make_series({0.5, 1.0, 2.0, 4.0, 8.0, 16.0});
  const auto ones = alpha.mul(0.0).add(1.0);
  const auto q = hemo::womersley_flow(ones, alpha, ones, 1.0, ones);
  out.writeln("alpha =", alpha.items<double>());
  out.writeln("|Q|   =", q.abs().items<double>());
  out.writeln("phase =", q.arg().mul(180.0 / std::numbers::pi).items<double>(), "deg");
}
```

Output

```text
alpha = [0.50000, 1.00000, 2.00000, 4.00000, 8.00000, 16.00000]
|Q|   = [0.09808, 0.38703, 1.29581, 2.21859, 2.63384, 2.87602]
phase = [-2.38579, -9.45266, -33.26157, -65.56827, -78.94055, -84.70773] deg
```
<!-- /example -->

### Example 3

An independent check: the axial force balance `pi R^2 A = 2 pi R tau_w + i rho omega Q` holds when `womersley_wall_shear` and `womersley_flow` are combined.

<!-- example: natsci/reference/hemodynamics/womersley_flow_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  // Axial force balance: pi R^2 A = 2 pi R tau_w + i rho omega Q, from the flow and the wall shear of the same oscillation.
  const double rho = 1060.0, mu = 3.5e-3, r = 0.0125, omega = 7.5, a = 40.0;
  const double alpha = r * std::sqrt(omega * rho / mu);
  const auto R = pluss::make_series({r}), Al = pluss::make_series({alpha}), W = pluss::make_series({omega}), G = pluss::make_series({a});
  const auto q = hemo::womersley_flow(R, Al, W, rho, G);
  const auto tau = hemo::womersley_wall_shear(R, Al, W, rho, mu, G);
  const auto flow = pluss::series::complex(q.re, q.im);
  const auto shear = pluss::series::complex(tau.re, tau.im);
  const auto i_rho_omega = pluss::series::complex(W.mul(0.0), W.mul(rho));
  const auto rhs = shear.mul(2.0 * std::numbers::pi * r).add(i_rho_omega.mul(flow));
  out.writeln("alpha                        =", alpha);
  out.writeln("pi R^2 A                     =", std::numbers::pi * r * r * a);
  out.writeln("2 pi R tau_w + i rho omega Q : real part =", rhs.real().items<double>(), " imaginary part =", rhs.imag().items<double>());
}
```

Output

```text
alpha                        = 18.8390741356
pi R^2 A                     = 0.0196349541
2 pi R tau_w + i rho omega Q : real part = [0.0196349541]  imaginary part = [0.0000000000]
```
<!-- /example -->

## See Also

- [`hemo::womersley_number`](womersley_number.md) gives `alpha`.
- [`hemo::womersley_wall_shear`](womersley_wall_shear.md) gives the wall shear that balances this flow.
- [`hemo::poiseuille_resistance`](poiseuille_resistance.md) is the steady limit.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="womersley_number.html">
    <span class="label">Previous</span>
    <span class="title">womersley_number</span>
  </a>
  <a class="next-link" href="womersley_velocity.html">
    <span class="label">Next</span>
    <span class="title">womersley_velocity</span>
  </a>
</div>
<!-- apiref:nav:end -->
