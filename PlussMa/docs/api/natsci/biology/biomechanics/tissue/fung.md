# `tis::fung`

[Back to Soft tissue mechanics](../tissue.md)

A Fung-type exponential strain-energy model of soft tissue.

## Signature

```cpp
tis::Isotropic tis::fung(
    Coeff c,
    Coeff b);
```

## What It Does

`W = (c / 2)(exp(b (I1 - 3)) - 1)`. The exponential gives the stiffening with strain that characterises skin, vessel walls and other soft tissue: the tangent stiffness rises roughly in proportion to the stress. The small-strain shear modulus is `c b`. A larger `b` makes the stiffening sharper.

A `Coeff` is a plain number or a `Series` with one value per parameter lane; it broadcasts against the stretches, so a parameter lane of shape `[P, 1]` with stretches `[N]` gives `[P, N]` stresses.

## Parameters

`c`
: Scale of the strain energy.

`b`
: Exponential rate. Zero gives no strain energy; larger values stiffen faster.

## Returns

`tis::Isotropic`, a material model with three functions of the strain invariants `I1 = l1^2 + l2^2 + l3^2` and `I2 = l1^-2 + l2^-2 + l3^-2`: `energy(I1, I2)` the strain energy per unit volume, `w1(I1, I2)` its derivative with respect to `I1` and `w2(I1, I2)` its derivative with respect to `I2`. Pass it to [`tis::uniaxial_stress`](uniaxial_stress.md), [`tis::equibiaxial_stress`](equibiaxial_stress.md) and [`tis::simple_shear`](simple_shear.md). Every model reduces to the shear modulus `mu0 = 2 (w1 + w2)` and Young's modulus `3 mu0` at small strain.

## Errors

None are raised.

## Practical Examples

### Example 1

The exponential stiffening: the secant modulus `stress / (stretch - 1)` at four stretches, for `c = 10, b = 2`.

<!-- example: natsci/reference/tissue/fung_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({1.05, 1.2, 1.4, 1.6});
  const auto stress = tis::uniaxial_stress(tis::fung(10.0, 2.0), lambda);
  out.writeln("stretch =", lambda.items<double>());
  out.writeln("stress  =", stress.items<double>());
  out.writeln("secant modulus =", stress.div(lambda.sub(1.0)).items<double>());
}
```

Output

```text
stretch = [1.050, 1.200, 1.400, 1.600]
stress  = [3.046, 15.019, 54.195, 195.555]
secant modulus = [60.926, 75.093, 135.487, 325.924]
```
<!-- /example -->

### Example 2

The closed form: `W1 = (c b / 2) exp(b (I1 - 3))`, so `stress = c b (l^2 - 1/l) exp(b (I1 - 3))` in uniaxial tension.

<!-- example: natsci/reference/tissue/fung_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto lambda = pluss::make_series({1.1, 1.3, 1.5});
  const auto x = lambda.square().add(lambda.reciprocal().mul(2.0)).sub(3.0);
  out.writeln("stress =", tis::uniaxial_stress(tis::fung(10.0, 2.0), lambda).items<double>());
  out.writeln("closed =", lambda.square().sub(lambda.reciprocal()).mul(20.0).mul(x.mul(2.0).exp()).items<double>());
}
```

Output

```text
stress = [6.36713, 29.08171, 101.69023]
closed = [6.36713, 29.08171, 101.69023]
```
<!-- /example -->

### Example 3

Lanes: three exponential rates at once. A larger `b` stiffens faster at the same stretch.

<!-- example: natsci/reference/tissue/fung_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto b = pluss::make_series({0.5, 2.0, 4.0}).unsqueeze(-1);
  const auto lambda = pluss::make_series({1.1, 1.3, 1.5});
  const auto stress = tis::uniaxial_stress(tis::fung(10.0, b), lambda);
  for (int i = 0; i < 3; ++i)
    out.writeln("b =", b.select(0, i).items<double>(), " stress =", stress.select(0, i).items<double>());
}
```

Output

```text
b = [0.500]  stress = [1.526, 5.161, 10.598]
b = [2.000]  stress = [6.367, 29.082, 101.690]
b = [4.000]  stress = [13.473, 91.852, 653.110]
```
<!-- /example -->

## See Also

- [`tis::gent`](gent.md) and [`tis::yeoh`](yeoh.md) are other stiffening models.
- [`tis::artery_stresses`](artery_stresses.md) uses an exponential for the fibres of a vessel wall.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="gent.html">
    <span class="label">Previous</span>
    <span class="title">gent</span>
  </a>
  <a class="next-link" href="uniaxial_stress.html">
    <span class="label">Next</span>
    <span class="title">uniaxial_stress</span>
  </a>
</div>
<!-- apiref:nav:end -->
