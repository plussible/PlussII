# `tis::gent`

[Back to Soft tissue mechanics](../tissue.md)

The Gent strain-energy model with a limit on extensibility.

## Signature

```cpp
tis::Isotropic tis::gent(
    Coeff mu,
    Coeff jm);
```

## What It Does

`W = -(mu Jm / 2) ln(1 - (I1 - 3) / Jm)`. The stress grows without bound as `I1 - 3` approaches the limiting value `Jm`, which models the finite extensibility of the polymer or collagen network. For `Jm` large it tends to the neo-Hookean model with the same `mu`. A deformation with `I1 - 3 > Jm` is outside the model and raises an error when stresses are evaluated.

A `Coeff` is a plain number or a `Series` with one value per parameter lane; it broadcasts against the stretches, so a parameter lane of shape `[P, 1]` with stretches `[N]` gives `[P, N]` stresses.

## Parameters

`mu`
: Small-strain shear modulus.

`jm`
: Limiting value of `I1 - 3`. Smaller values give a sharper stiffening.

## Returns

`tis::Isotropic`, a material model with three functions of the strain invariants `I1 = l1^2 + l2^2 + l3^2` and `I2 = l1^-2 + l2^-2 + l3^-2`: `energy(I1, I2)` the strain energy per unit volume, `w1(I1, I2)` its derivative with respect to `I1` and `w2(I1, I2)` its derivative with respect to `I2`. Pass it to [`tis::uniaxial_stress`](uniaxial_stress.md), [`tis::equibiaxial_stress`](equibiaxial_stress.md) and [`tis::simple_shear`](simple_shear.md). Every model reduces to the shear modulus `mu0 = 2 (w1 + w2)` and Young's modulus `3 mu0` at small strain.

## Errors

Evaluating a stress at a deformation with `I1 - 3 > Jm` raises `pluss::Error` (message beginning `natsci:`).

## Practical Examples

### Example 1

Stress rises steeply near the extensibility limit: `mu = 40, Jm = 20`, uniaxial stress at increasing stretch against the neo-Hookean value.

<!-- example: natsci/reference/tissue/gent_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({1.5, 2.5, 3.5, 4.0});
  out.writeln("stretch =", lambda.items<double>());
  out.writeln("Gent    =", tis::uniaxial_stress(tis::gent(40.0, 20.0), lambda).items<double>());
  out.writeln("neo-Hookean =", tis::uniaxial_stress(tis::neo_hookean(40.0), lambda).items<double>());
}
```

Output

```text
stretch = [1.500, 2.500, 3.500, 4.000]
Gent    = [65.236, 293.417, 940.351, 1938.462]
neo-Hookean = [63.333, 234.000, 478.571, 630.000]
```
<!-- /example -->

### Example 2

The limit of large `jm`: with `Jm = 1e6` the stress matches the neo-Hookean value to six digits.

<!-- example: natsci/reference/tissue/gent_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto lambda = pluss::make_series({1.2, 1.8, 2.5});
  const auto a = tis::uniaxial_stress(tis::gent(40.0, 1e6), lambda);
  const auto b = tis::uniaxial_stress(tis::neo_hookean(40.0), lambda);
  out.writeln("relative difference =", a.sub(b).abs().div(b).items<double>());
}
```

Output

```text
relative difference = [1.07e-07, 1.35e-06, 4.05e-06]
```
<!-- /example -->

### Example 3

Beyond the limit the model has no stress: `Jm = 5` at stretch 3 has `I1 - 3 = 9 + 2/3 - 3`, above the limit, and the call says so.

<!-- example: natsci/reference/tissue/gent_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    tis::uniaxial_stress(tis::gent(40.0, 5.0), pluss::make_series({3.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: gent: the deformation exceeds the limiting extensibility (I1 - 3 must not exceed Jm)
```
<!-- /example -->

## See Also

- [`tis::neo_hookean`](neo_hookean.md) is the limit of large `jm`.
- [`tis::fung`](fung.md) and [`tis::yeoh`](yeoh.md) are other stiffening models.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="yeoh.html">
    <span class="label">Previous</span>
    <span class="title">yeoh</span>
  </a>
  <a class="next-link" href="fung.html">
    <span class="label">Next</span>
    <span class="title">fung</span>
  </a>
</div>
<!-- apiref:nav:end -->
