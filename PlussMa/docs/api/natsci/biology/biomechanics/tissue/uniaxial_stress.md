# `tis::uniaxial_stress`

[Back to Soft tissue mechanics](../tissue.md)

The Cauchy stress of an incompressible isotropic material in uniaxial tension.

## Signature

```cpp
pluss::Series tis::uniaxial_stress(
    const tis::Isotropic& m,
    const pluss::Series& lambda);
```

## What It Does

Stretches a block of incompressible material along one axis by the ratio `lambda`, with the lateral faces free, so the lateral stretches are `lambda^(-1/2)`. The stress in the direction of the pull is `2 (lambda^2 - 1/lambda)(W1 + W2 / lambda)`. This is the stress of a tensile test, in the unit of the model's moduli.

## Parameters

`m`
: A model from [`tis::neo_hookean`](neo_hookean.md), [`tis::mooney_rivlin`](mooney_rivlin.md), [`tis::yeoh`](yeoh.md), [`tis::gent`](gent.md) or [`tis::fung`](fung.md).

`lambda`
: Stretch ratios, positive. Values below 1 are compression and give negative stress.

## Returns

A `Series` of stresses, shaped by broadcasting the stretches with the model parameters.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when a stretch is not positive.

## Practical Examples

### Example 1

Tension and compression: the stress is positive for stretch above 1 and negative below, for four models with matching small-strain stiffness.

<!-- example: natsci/reference/tissue/uniaxial_stress_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({0.7, 0.9, 1.1, 1.4});
  out.writeln("stretch =", lambda.items<double>());
  out.writeln("neo-Hookean   =", tis::uniaxial_stress(tis::neo_hookean(40.0), lambda).items<double>());
  out.writeln("Mooney-Rivlin =", tis::uniaxial_stress(tis::mooney_rivlin(15.0, 5.0), lambda).items<double>());
  out.writeln("Yeoh          =", tis::uniaxial_stress(tis::yeoh(20.0, 0.0, 0.5), lambda).items<double>());
  out.writeln("Fung          =", tis::uniaxial_stress(tis::fung(20.0, 2.0), lambda).items<double>());
}
```

Output

```text
stretch = [0.700, 0.900, 1.100, 1.400]
neo-Hookean   = [-37.543, -12.044, 12.036, 49.829]
Mooney-Rivlin = [-41.565, -12.379, 11.763, 46.269]
Yeoh          = [-37.882, -12.045, 12.037, 50.393]
Fung          = [-75.171, -12.846, 12.734, 108.390]
```
<!-- /example -->

### Example 2

The stress of a stretch ratio of exactly 1 is zero, and the small-strain slope is 3 times the shear modulus (Young's modulus) for every model.

<!-- example: natsci/reference/tissue/uniaxial_stress_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto lambda = pluss::make_series({1.0, 1.0001});
  const auto slope = [&](const tis::Isotropic &model) { return tis::uniaxial_stress(model, lambda).items<double>()[1] / 1e-4; };
  out.writeln("stress at stretch 1 =", tis::uniaxial_stress(tis::neo_hookean(40.0), lambda).items<double>()[0]);
  out.writeln("neo-Hookean slope   =", slope(tis::neo_hookean(40.0)), " expected 3 mu0 =", 3.0 * 40.0);
  out.writeln("Mooney-Rivlin slope =", slope(tis::mooney_rivlin(15.0, 5.0)), " expected 3 mu0 =", 3.0 * 2.0 * 20.0);
  out.writeln("Fung slope          =", slope(tis::fung(20.0, 2.0)), " expected 3 mu0 =", 3.0 * 20.0 * 2.0);
}
```

Output

```text
stress at stretch 1 = 0.000
neo-Hookean slope   = 120.000  expected 3 mu0 = 120.000
Mooney-Rivlin slope = 119.997  expected 3 mu0 = 120.000
Fung slope          = 120.000  expected 3 mu0 = 120.000
```
<!-- /example -->

### Example 3

A non-positive stretch is rejected.

<!-- example: natsci/reference/tissue/uniaxial_stress_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    tis::uniaxial_stress(tis::neo_hookean(40.0), pluss::make_series({1.2, -0.5}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: uniaxial_stress: stretch ratios must be positive
```
<!-- /example -->

## See Also

- [`tis::equibiaxial_stress`](equibiaxial_stress.md) and [`tis::simple_shear`](simple_shear.md) are the other deformations.
- [`tis::ogden_uniaxial`](ogden_uniaxial.md) is the principal-stretch form.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fung.html">
    <span class="label">Previous</span>
    <span class="title">fung</span>
  </a>
  <a class="next-link" href="equibiaxial_stress.html">
    <span class="label">Next</span>
    <span class="title">equibiaxial_stress</span>
  </a>
</div>
<!-- apiref:nav:end -->
