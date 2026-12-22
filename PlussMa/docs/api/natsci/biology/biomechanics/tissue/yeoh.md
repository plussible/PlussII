# `tis::yeoh`

[Back to Soft tissue mechanics](../tissue.md)

The Yeoh strain-energy model: a cubic in the first invariant.

## Signature

```cpp
tis::Isotropic tis::yeoh(
    Coeff c10,
    Coeff c20,
    Coeff c30);
```

## What It Does

`W = c10 (I1 - 3) + c20 (I1 - 3)^2 + c30 (I1 - 3)^3`, which lets the stiffness change with strain: a negative `c20` softens at moderate stretch and a positive `c30` stiffens at large stretch, the pattern of many elastomers and soft tissues. The small-strain shear modulus is `2 c10`.

A `Coeff` is a plain number or a `Series` with one value per parameter lane; it broadcasts against the stretches, so a parameter lane of shape `[P, 1]` with stretches `[N]` gives `[P, N]` stresses.

## Parameters

`c10`, `c20`, `c30`
: The polynomial coefficients. `c10` sets the initial stiffness; `c20` and `c30` bend the stress-stretch curve at moderate and large stretch.

## Returns

`tis::Isotropic`, a material model with three functions of the strain invariants `I1 = l1^2 + l2^2 + l3^2` and `I2 = l1^-2 + l2^-2 + l3^-2`: `energy(I1, I2)` the strain energy per unit volume, `w1(I1, I2)` its derivative with respect to `I1` and `w2(I1, I2)` its derivative with respect to `I2`. Pass it to [`tis::uniaxial_stress`](uniaxial_stress.md), [`tis::equibiaxial_stress`](equibiaxial_stress.md) and [`tis::simple_shear`](simple_shear.md). Every model reduces to the shear modulus `mu0 = 2 (w1 + w2)` and Young's modulus `3 mu0` at small strain.

## Errors

None are raised.

## Practical Examples

### Example 1

Uniaxial stress against the closed form with `I1 - 3 = l^2 + 2/l - 3`.

<!-- example: natsci/reference/tissue/yeoh_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto lambda = pluss::make_series({1.1, 1.5, 2.0, 2.5});
  const auto stress = tis::uniaxial_stress(tis::yeoh(20.0, -2.0, 0.3), lambda);
  const auto x = lambda.square().add(lambda.reciprocal().mul(2.0)).sub(3.0);
  const auto slope = x.mul(-4.0).add(20.0).add(x.square().mul(0.9));
  out.writeln("stress =", stress.items<double>());
  out.writeln("closed =", lambda.square().sub(lambda.reciprocal()).mul(2.0).mul(slope).items<double>());
}
```

Output

```text
stress = [11.9690, 56.9142, 109.2000, 217.1783]
closed = [11.9690, 56.9142, 109.2000, 217.1783]
```
<!-- /example -->

### Example 2

The small-strain limit is the initial shear modulus: stress over strain at stretch 1.001 is `3 * 2 c10`, the Young's modulus.

<!-- example: natsci/reference/tissue/yeoh_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({1.001});
  const auto stress = tis::uniaxial_stress(tis::yeoh(20.0, -2.0, 0.3), lambda);
  out.writeln("stress / strain =", stress.div(lambda.sub(1.0)).items<double>(), " 6 c10 =", 6.0 * 20.0);
}
```

Output

```text
stress / strain = [120.000]  6 c10 = 120.000
```
<!-- /example -->

### Example 3

Stiffening: the secant modulus `stress / (stretch - 1)` rises at large stretch when `c30` is positive.

<!-- example: natsci/reference/tissue/yeoh_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({1.2, 1.6, 2.0, 2.4});
  const auto flat = tis::uniaxial_stress(tis::yeoh(20.0, 0.0, 0.0), lambda);
  const auto stiff = tis::uniaxial_stress(tis::yeoh(20.0, 0.0, 0.5), lambda);
  out.writeln("secant modulus, c30 = 0   =", flat.div(lambda.sub(1.0)).items<double>());
  out.writeln("secant modulus, c30 = 0.5 =", stiff.div(lambda.sub(1.0)).items<double>());
}
```

Output

```text
secant modulus, c30 = 0   = [121.333, 129.000, 140.000, 152.667]
secant modulus, c30 = 0.5 = [121.437, 135.348, 182.000, 300.510]
```
<!-- /example -->

## See Also

- [`tis::neo_hookean`](neo_hookean.md) is the case `c20 = c30 = 0`.
- [`tis::gent`](gent.md) and [`tis::fung`](fung.md) are other stiffening models.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mooney_rivlin.html">
    <span class="label">Previous</span>
    <span class="title">mooney_rivlin</span>
  </a>
  <a class="next-link" href="gent.html">
    <span class="label">Next</span>
    <span class="title">gent</span>
  </a>
</div>
<!-- apiref:nav:end -->
