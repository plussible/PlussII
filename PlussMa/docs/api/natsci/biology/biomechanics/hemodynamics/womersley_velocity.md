# `hemo::womersley_velocity`

[Back to Haemodynamics](../hemodynamics.md)

The complex amplitude of the axial velocity at a relative radius in Womersley flow.

## Signature

```cpp
hemo::Complex hemo::womersley_velocity(
    const pluss::Series& relative_radius,
    const pluss::Series& alpha,
    const pluss::Series& omega,
    const Coeff& density,
    const pluss::Series& gradient);
```

## What It Does

The velocity profile of oscillating flow in a rigid tube under the gradient `A e^{i w t}` is

```{math}
u(r,t) = \mathrm{Re}\left\{\frac{A}{i\,\rho\,\omega}\left[1 - \frac{J_0(\Lambda\,r/R)}{J_0(\Lambda)}\right]e^{i\omega t}\right\}.
```

This function returns the complex amplitude (the bracketed factor) at a relative radius `s = r / R` between 0 on the axis and 1 at the wall. The velocity is zero at the wall for every `alpha`. At low `alpha` the profile is the parabola of steady flow; at high `alpha` it is flat in the core with a thin oscillating layer near the wall, and its phase differs between core and wall.

## Parameters

`relative_radius`
: Radius as a fraction of the tube radius, `0 <= s <= 1`.

`alpha`
: Womersley number.

`omega`
: Angular frequency in rad/s.

`density`
: Fluid density. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`gradient`
: Pressure-gradient amplitude `A`. The `Series` arguments broadcast against each other.

## Returns

A `hemo::Complex` with fields `re` and `im`: the complex velocity amplitude, in the units of `A / (rho omega)`.

## Errors

None are raised; the arguments are not validated, so a zero divisor gives non-finite values.

## Practical Examples

### Example 1

Low `alpha`: the profile is the Poiseuille parabola `A alpha^2 (1 - s^2) / (4 rho omega)`, in phase with the gradient.

<!-- example: natsci/reference/hemodynamics/womersley_velocity_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(5));
  const double alpha = 0.1, rho = 1.0, omega = 1.0, a = 1.0;
  const auto s = pluss::make_series({0.0, 0.5, 0.9, 1.0});
  const auto ones = s.mul(0.0).add(1.0);
  const auto u = hemo::womersley_velocity(s, ones.mul(alpha), ones.mul(omega), rho, ones.mul(a));
  out.writeln("s         =", s.items<double>());
  out.writeln("Re u      =", u.re.items<double>());
  out.writeln("Im u      =", u.im.items<double>());
  out.writeln("parabola  =", s.square().neg().add(1.0).mul(a * alpha * alpha / (4.0 * rho * omega)).items<double>());
}
```

Output

```text
s         = [0.00000e+00, 5.00000e-01, 9.00000e-01, 1.00000e+00]
Re u      = [2.49999e-03, 1.87499e-03, 4.74999e-04, 7.02560e-17]
Im u      = [-4.68749e-06, -3.22265e-06, -6.50154e-07, 2.22045e-16]
parabola  = [2.50000e-03, 1.87500e-03, 4.75000e-04, 0.00000e+00]
```
<!-- /example -->

### Example 2

High `alpha` (10): the core is nearly flat, with modulus close to 1 and a lag of about 90 degrees behind the gradient; the modulus falls to zero only in a thin layer near the wall, where the lag shrinks.

<!-- example: natsci/reference/hemodynamics/womersley_velocity_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto s = pluss::make_series({0.0, 0.5, 0.8, 0.9, 0.95, 0.99});
  const auto ones = s.mul(0.0).add(1.0);
  const auto u = hemo::womersley_velocity(s, ones.mul(10.0), ones, 1.0, ones);
  out.writeln("s     =", s.items<double>());
  out.writeln("|u|   =", u.abs().items<double>());
  out.writeln("phase =", u.arg().mul(180.0 / std::numbers::pi).items<double>(), "deg");
}
```

Output

```text
s     = [0.00000, 0.50000, 0.80000, 0.90000, 0.95000, 0.99000]
|u|   = [0.99382, 1.03836, 0.99531, 0.69311, 0.40915, 0.09341]
phase = [-89.85527, -90.90265, -74.30956, -60.77383, -52.35174, -44.81681] deg
```
<!-- /example -->

### Example 3

The wall velocity is zero for every Womersley number: five values of `alpha` at `s = 1`.

<!-- example: natsci/reference/hemodynamics/womersley_velocity_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace hemo = pluss::subsp::natsci::biology::biomechanics::hemodynamics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const auto alpha = pluss::make_series({0.1, 1.0, 3.0, 10.0, 30.0});
  const auto ones = alpha.mul(0.0).add(1.0);
  const auto u = hemo::womersley_velocity(ones, alpha, ones, 1.0, ones);
  out.writeln("alpha      =", alpha.items<double>());
  out.writeln("|u(wall)|  =", u.abs().items<double>());
}
```

Output

```text
alpha      = [1.000e-01, 1.000e+00, 3.000e+00, 1.000e+01, 3.000e+01]
|u(wall)|  = [0.000e+00, 0.000e+00, 0.000e+00, 0.000e+00, 0.000e+00]
```
<!-- /example -->

## See Also

- [`hemo::womersley_flow`](womersley_flow.md) integrates this profile over the cross-section.
- [`hemo::womersley_number`](womersley_number.md) gives `alpha`.
- [`hemo::bessel_j01`](bessel_j01.md) evaluates the Bessel functions inside.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="womersley_flow.html">
    <span class="label">Previous</span>
    <span class="title">womersley_flow</span>
  </a>
  <a class="next-link" href="womersley_wall_shear.html">
    <span class="label">Next</span>
    <span class="title">womersley_wall_shear</span>
  </a>
</div>
<!-- apiref:nav:end -->
