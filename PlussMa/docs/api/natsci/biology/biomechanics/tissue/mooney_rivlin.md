# `tis::mooney_rivlin`

[Back to Soft tissue mechanics](../tissue.md)

The Mooney-Rivlin strain-energy model with two invariants.

## Signature

```cpp
tis::Isotropic tis::mooney_rivlin(
    Coeff c10,
    Coeff c01);
```

## What It Does

`W = c10 (I1 - 3) + c01 (I2 - 3)`, a two-parameter extension of the neo-Hookean model that fits tension and shear of rubber-like tissue better. The small-strain shear modulus is `2 (c10 + c01)`. With `c01 = 0` it is neo-Hookean with `mu = 2 c10`. Uniaxial stress is `2 (l^2 - 1/l)(c10 + c01 / l)`.

A `Coeff` is a plain number or a `Series` with one value per parameter lane; it broadcasts against the stretches, so a parameter lane of shape `[P, 1]` with stretches `[N]` gives `[P, N]` stresses.

## Parameters

`c10`
: Coefficient of `I1 - 3`.

`c01`
: Coefficient of `I2 - 3`. A positive value stiffens the response in biaxial more than in uniaxial tension.

## Returns

`tis::Isotropic`, a material model with three functions of the strain invariants `I1 = l1^2 + l2^2 + l3^2` and `I2 = l1^-2 + l2^-2 + l3^-2`: `energy(I1, I2)` the strain energy per unit volume, `w1(I1, I2)` its derivative with respect to `I1` and `w2(I1, I2)` its derivative with respect to `I2`. Pass it to [`tis::uniaxial_stress`](uniaxial_stress.md), [`tis::equibiaxial_stress`](equibiaxial_stress.md) and [`tis::simple_shear`](simple_shear.md). Every model reduces to the shear modulus `mu0 = 2 (w1 + w2)` and Young's modulus `3 mu0` at small strain.

## Errors

None are raised.

## Practical Examples

### Example 1

Uniaxial stress against the closed form `2 (l^2 - 1/l)(c10 + c01 / l)`.

<!-- example: natsci/reference/tissue/mooney_rivlin_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto lambda = pluss::make_series({1.1, 1.25, 1.5, 2.0});
  const auto stress = tis::uniaxial_stress(tis::mooney_rivlin(15.0, 5.0), lambda);
  out.writeln("stress =", stress.items<double>());
  out.writeln("closed =", lambda.square().sub(lambda.reciprocal()).mul(2.0).mul(lambda.reciprocal().mul(5.0).add(15.0)).items<double>());
}
```

Output

```text
stress = [11.7628, 28.9750, 58.0556, 122.5000]
closed = [11.7628, 28.9750, 58.0556, 122.5000]
```
<!-- /example -->

### Example 2

The special case `c01 = 0` is neo-Hookean with `mu = 2 c10`.

<!-- example: natsci/reference/tissue/mooney_rivlin_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto lambda = pluss::make_series({1.1, 1.5, 2.0});
  const auto a = tis::uniaxial_stress(tis::mooney_rivlin(20.0, 0.0), lambda);
  const auto b = tis::uniaxial_stress(tis::neo_hookean(40.0), lambda);
  out.writeln("largest difference =", a.sub(b).abs().amax().item<double>());
}
```

Output

```text
largest difference = 0.00e+00
```
<!-- /example -->

### Example 3

Equibiaxial against uniaxial tension: the same material and stretch give more stress in equibiaxial tension, `2 (l^2 - l^-4)(c10 + l^2 c01)`.

<!-- example: natsci/reference/tissue/mooney_rivlin_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto model = tis::mooney_rivlin(15.0, 5.0);
  const auto lambda = pluss::make_series({1.1, 1.25, 1.5});
  out.writeln("uniaxial    =", tis::uniaxial_stress(model, lambda).items<double>());
  out.writeln("equibiaxial =", tis::equibiaxial_stress(model, lambda).items<double>());
}
```

Output

```text
uniaxial    = [11.7628, 28.9750, 58.0556]
equibiaxial = [22.1861, 52.6011, 107.7546]
```
<!-- /example -->

## See Also

- [`tis::neo_hookean`](neo_hookean.md) is the case `c01 = 0`.
- [`tis::uniaxial_stress`](uniaxial_stress.md) gives the stress.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="neo_hookean.html">
    <span class="label">Previous</span>
    <span class="title">neo_hookean</span>
  </a>
  <a class="next-link" href="yeoh.html">
    <span class="label">Next</span>
    <span class="title">yeoh</span>
  </a>
</div>
<!-- apiref:nav:end -->
