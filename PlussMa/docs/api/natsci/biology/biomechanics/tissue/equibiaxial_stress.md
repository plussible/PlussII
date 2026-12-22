# `tis::equibiaxial_stress`

[Back to Soft tissue mechanics](../tissue.md)

The Cauchy stress of an incompressible isotropic material stretched equally in two directions.

## Signature

```cpp
pluss::Series tis::equibiaxial_stress(
    const tis::Isotropic& m,
    const pluss::Series& lambda);
```

## What It Does

Stretches a sheet by the same ratio `lambda` in two perpendicular directions with the faces free, so the thickness stretches by `lambda^-2`. The stress in each stretched direction is `2 (lambda^2 - lambda^-4)(W1 + lambda^2 W2)`. It models inflation of a membrane such as a bladder or a heart-valve leaflet.

## Parameters

`m`
: A model from the constructors of this page set.

`lambda`
: Stretch ratios, positive.

## Returns

A `Series` of in-plane stresses.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when a stretch is not positive.

## Practical Examples

### Example 1

Neo-Hookean in equibiaxial tension against the closed form `mu (l^2 - l^-4)`.

<!-- example: natsci/reference/tissue/equibiaxial_stress_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto lambda = pluss::make_series({1.1, 1.3, 1.6});
  out.writeln("stress =", tis::equibiaxial_stress(tis::neo_hookean(40.0), lambda).items<double>());
  out.writeln("closed =", lambda.square().sub(lambda.pow(-4.0)).mul(40.0).items<double>());
}
```

Output

```text
stress = [21.0795, 53.5949, 96.2965]
closed = [21.0795, 53.5949, 96.2965]
```
<!-- /example -->

### Example 2

At small strain the equibiaxial stress at stretch `1 + e` is `6 mu0 e`, twice the uniaxial `3 mu0 e`, because both in-plane directions are pulled. Checked at stretch 1.0001 for a Mooney-Rivlin material with `mu0 = 40`.

<!-- example: natsci/reference/tissue/equibiaxial_stress_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto model = tis::mooney_rivlin(15.0, 5.0);
  const auto lambda = pluss::make_series({1.0001});
  const double biaxial = tis::equibiaxial_stress(model, lambda).items<double>()[0] / 1e-4, uniaxial = tis::uniaxial_stress(model, lambda).items<double>()[0] / 1e-4;
  out.writeln("equibiaxial slope =", biaxial, " uniaxial slope =", uniaxial, " ratio =", biaxial / uniaxial, " 6 mu0 =", 6.0 * 40.0);
}
```

Output

```text
equibiaxial slope = 239.976  uniaxial slope = 119.997  ratio = 2.000  6 mu0 = 240.000
```
<!-- /example -->

### Example 3

Equibiaxial against uniaxial for the Fung model at the same stretch.

<!-- example: natsci/reference/tissue/equibiaxial_stress_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto model = tis::fung(10.0, 2.0);
  const auto lambda = pluss::make_series({1.05, 1.15, 1.25});
  out.writeln("uniaxial    =", tis::uniaxial_stress(model, lambda).items<double>());
  out.writeln("equibiaxial =", tis::equibiaxial_stress(model, lambda).items<double>());
}
```

Output

```text
uniaxial    = [3.046, 10.247, 21.106]
equibiaxial = [5.915, 23.163, 67.169]
```
<!-- /example -->

## See Also

- [`tis::uniaxial_stress`](uniaxial_stress.md) and [`tis::simple_shear`](simple_shear.md) are the other deformations.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="uniaxial_stress.html">
    <span class="label">Previous</span>
    <span class="title">uniaxial_stress</span>
  </a>
  <a class="next-link" href="simple_shear.html">
    <span class="label">Next</span>
    <span class="title">simple_shear</span>
  </a>
</div>
<!-- apiref:nav:end -->
