# `tis::artery_stresses`

[Back to Soft tissue mechanics](../tissue.md)

The wall stresses of a fibre-reinforced artery under circumferential and axial stretch.

## Signature

```cpp
tis::ArteryStress tis::artery_stresses(
    const tis::Hgo& m,
    const pluss::Series& lambda_theta,
    const pluss::Series& lambda_z);
```

## What It Does

The wall of an artery is an incompressible neo-Hookean matrix reinforced by two symmetric families of collagen fibres, at the angle `gamma` to the circumferential direction, with an exponential response that acts only in tension. With fibre dispersion `kappa`,

```{math}
W = c_{10} (I_1 - 3) + \frac{k_1}{2 k_2} \sum_{\alpha = 1, 2} \left(e^{k_2 \langle E_\alpha \rangle^2} - 1\right), \qquad E = \kappa (I_1 - 3) + (1 - 3 \kappa)(I_4 - 1),
```

with `I4 = l_t^2 cos^2 gamma + l_z^2 sin^2 gamma`, `<x>` the positive part and the radial stretch `l_r = 1 / (l_t l_z)`. The function returns the stress differences `sigma_tt - sigma_rr` and `sigma_zz - sigma_rr`; for a thin wall the radial stress is zero, so these are the circumferential and axial wall stresses. Fibres are slack in compression and under small stretch: the response is then that of the matrix alone, and it stiffens sharply once they are taut.

`tis::Hgo` with fields:

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `c10` | `Coeff` | 1 | Matrix modulus (`mu = 2 c10`). |
| `k1` | `Coeff` | 1 | Fibre stiffness. |
| `k2` | `Coeff` | 1 | Exponential rate of the fibre response: larger values give a sharper stiffening. |
| `kappa` | `Coeff` | 0 | Fibre dispersion from 0 (aligned) to 1/3 (isotropic fibres). |
| `gamma` | `Coeff` | 0.7854 | Fibre angle from the circumferential direction, in radians. |

## Parameters

`m`
: The material parameters, see above.

`lambda_theta`, `lambda_z`
: Circumferential and axial stretches, same shape.

## Returns

`tis::ArteryStress` with fields:

| Field | Type | Meaning |
|---|---|---|
| `theta_minus_radial` | `Series` | `sigma_tt - sigma_rr`. |
| `axial_minus_radial` | `Series` | `sigma_zz - sigma_rr`. |

## Errors

None are raised.

## Practical Examples

### Example 1

Without fibres (`k1 = 0`) the wall is neo-Hookean: the stress differences are `2 c10 (l_t^2 - l_r^2)` and `2 c10 (l_z^2 - l_r^2)`.

<!-- example: natsci/reference/tissue/artery_stresses_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const tis::Hgo matrix_only{.c10 = 20.0, .k1 = 0.0};
  const auto lt = pluss::make_series({1.1, 1.3}), lz = pluss::make_series({1.0, 1.1});
  const auto lr = lt.mul(lz).reciprocal();
  const auto s = tis::artery_stresses(matrix_only, lt, lz);
  out.writeln("circumferential =", s.theta_minus_radial.items<double>(), " closed", lt.square().sub(lr.square()).mul(40.0).items<double>());
  out.writeln("axial           =", s.axial_minus_radial.items<double>(), " closed", lz.square().sub(lr.square()).mul(40.0).items<double>());
}
```

Output

```text
circumferential = [15.3421, 48.0391]  closed [15.3421, 48.0391]
axial           = [6.9421, 28.8391]  closed [6.9421, 28.8391]
```
<!-- /example -->

### Example 2

Fibre stiffening: with fibres at 0.6 rad, the circumferential stress at five stretches rises much faster than the matrix alone; at stretch 1 and below the fibres are slack and the two agree.

<!-- example: natsci/reference/tissue/artery_stresses_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const tis::Hgo with_fibres{.c10 = 20.0, .k1 = 10.0, .k2 = 2.0, .kappa = 0.1, .gamma = 0.6};
  const tis::Hgo matrix_only{.c10 = 20.0, .k1 = 0.0, .k2 = 2.0, .kappa = 0.1, .gamma = 0.6};
  const auto lt = pluss::make_series({0.9, 1.0, 1.1, 1.2, 1.3}), lz = pluss::make_series({1.0, 1.0, 1.0, 1.0, 1.0});
  out.writeln("stretch      =", lt.items<double>());
  out.writeln("with fibres  =", tis::artery_stresses(with_fibres, lt, lz).theta_minus_radial.items<double>());
  out.writeln("matrix alone =", tis::artery_stresses(matrix_only, lt, lz).theta_minus_radial.items<double>());
}
```

Output

```text
stretch      = [0.900, 1.000, 1.100, 1.200, 1.300]
with fibres  = [-16.983, 0.000, 17.952, 37.332, 60.816]
matrix alone = [-16.983, 0.000, 15.342, 29.822, 43.931]
```
<!-- /example -->

### Example 3

Fibre dispersion: with `kappa = 1/3` the fibres are isotropic and the result no longer depends on the fibre angle, while with `kappa = 0` it does.

<!-- example: natsci/reference/tissue/artery_stresses_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto lt = pluss::make_series({1.3}), lz = pluss::make_series({1.1});
  for (double kappa : {0.0, 1.0 / 3.0}) {
    const auto a = tis::artery_stresses({.c10 = 20.0, .k1 = 10.0, .k2 = 2.0, .kappa = kappa, .gamma = 0.4}, lt, lz).theta_minus_radial.items<double>()[0];
    const auto b = tis::artery_stresses({.c10 = 20.0, .k1 = 10.0, .k2 = 2.0, .kappa = kappa, .gamma = 1.1}, lt, lz).theta_minus_radial.items<double>()[0];
    out.writeln("kappa =", kappa, " stress at gamma 0.4 =", a, " at gamma 1.1 =", b);
  }
}
```

Output

```text
kappa = 0.0000  stress at gamma 0.4 = 123.8695  at gamma 1.1 = 53.2356
kappa = 0.3333  stress at gamma 0.4 = 50.1866  at gamma 1.1 = 50.1866
```
<!-- /example -->

### Example 4

Lanes: a fibre angle per lane, from near-circumferential to near-axial, at the same stretches. The axial stress rises as the fibres turn towards the axis.

<!-- example: natsci/reference/tissue/artery_stresses_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto gamma = pluss::make_series({0.3, 0.7854, 1.2});
  const tis::Hgo m{.c10 = 20.0, .k1 = 10.0, .k2 = 2.0, .kappa = 0.0, .gamma = gamma};
  const auto lt = gamma.mul(0.0).add(1.2), lz = gamma.mul(0.0).add(1.2);
  const auto s = tis::artery_stresses(m, lt, lz);
  out.writeln("fibre angle   =", gamma.items<double>());
  out.writeln("circumferential =", s.theta_minus_radial.items<double>());
  out.writeln("axial           =", s.axial_minus_radial.items<double>());
}
```

Output

```text
fibre angle   = [0.300, 0.785, 1.200]
circumferential = [72.378, 56.974, 43.211]
axial           = [41.570, 56.974, 70.737]
```
<!-- /example -->

## See Also

- [`tis::fung`](fung.md) is the isotropic exponential model.
- [`tis::neo_hookean`](neo_hookean.md) is the matrix alone.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ogden_uniaxial.html">
    <span class="label">Previous</span>
    <span class="title">ogden_uniaxial</span>
  </a>
</div>
<!-- apiref:nav:end -->
