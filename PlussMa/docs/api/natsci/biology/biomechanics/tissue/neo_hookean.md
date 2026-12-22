# `tis::neo_hookean`

[Back to Soft tissue mechanics](../tissue.md)

The neo-Hookean strain-energy model of an incompressible rubber-like tissue.

## Signature

```cpp
tis::Isotropic tis::neo_hookean(
    Coeff mu);
```

## What It Does

The simplest finite-strain model, `W = mu / 2 (I1 - 3)`, with one parameter: the shear modulus. It follows the stress of an elastic network at moderate stretch, but it does not stiffen as the stretch grows, as soft tissue does; for that see [`tis::fung`](fung.md), [`tis::gent`](gent.md) and [`tis::yeoh`](yeoh.md). Uniaxial stress is `mu (l^2 - 1/l)`.

A `Coeff` is a plain number or a `Series` with one value per parameter lane; it broadcasts against the stretches, so a parameter lane of shape `[P, 1]` with stretches `[N]` gives `[P, N]` stresses.

## Parameters

`mu`
: Shear modulus in the unit of the stress, for example kPa. A `Series` gives one model per parameter lane.

## Returns

`tis::Isotropic`, a material model with three functions of the strain invariants `I1 = l1^2 + l2^2 + l3^2` and `I2 = l1^-2 + l2^-2 + l3^-2`: `energy(I1, I2)` the strain energy per unit volume, `w1(I1, I2)` its derivative with respect to `I1` and `w2(I1, I2)` its derivative with respect to `I2`. Pass it to [`tis::uniaxial_stress`](uniaxial_stress.md), [`tis::equibiaxial_stress`](equibiaxial_stress.md) and [`tis::simple_shear`](simple_shear.md). Every model reduces to the shear modulus `mu0 = 2 (w1 + w2)` and Young's modulus `3 mu0` at small strain.

## Errors

None are raised.

## Practical Examples

### Example 1

Uniaxial tension at five stretches against the closed form `mu (l^2 - 1/l)`.

<!-- example: natsci/reference/tissue/neo_hookean_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto lambda = pluss::make_series({1.0, 1.1, 1.25, 1.5, 2.0});
  const auto stress = tis::uniaxial_stress(tis::neo_hookean(40.0), lambda);
  out.writeln("stretch =", lambda.items<double>());
  out.writeln("stress  =", stress.items<double>());
  out.writeln("closed  =", lambda.square().sub(lambda.reciprocal()).mul(40.0).items<double>());
}
```

Output

```text
stretch = [1.0000, 1.1000, 1.2500, 1.5000, 2.0000]
stress  = [0.0000, 12.0364, 30.5000, 63.3333, 140.0000]
closed  = [0.0000, 12.0364, 30.5000, 63.3333, 140.0000]
```
<!-- /example -->

### Example 2

The strain energy and its invariant derivatives: `W = mu / 2 (I1 - 3)`, `W1 = mu / 2`, `W2 = 0`, evaluated at a stretched state.

<!-- example: natsci/reference/tissue/neo_hookean_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto model = tis::neo_hookean(40.0);
  const auto i1 = pluss::make_series({3.0, 4.0, 6.0}), i2 = pluss::make_series({3.0, 4.0, 6.0});
  out.writeln("energy =", model.energy(i1, i2).items<double>());
  out.writeln("w1     =", model.w1(i1, i2).items<double>(), " w2 =", model.w2(i1, i2).items<double>());
}
```

Output

```text
energy = [0.0000, 20.0000, 60.0000]
w1     = [20.0000, 20.0000, 20.0000]  w2 = [0.0000, 0.0000, 0.0000]
```
<!-- /example -->

### Example 3

Lanes: three shear moduli in one call, stresses of shape `[3, 3]`.

<!-- example: natsci/reference/tissue/neo_hookean_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto mu = pluss::make_series({10.0, 40.0, 160.0}).unsqueeze(-1);
  const auto lambda = pluss::make_series({1.1, 1.3, 1.6});
  const auto stress = tis::uniaxial_stress(tis::neo_hookean(mu), lambda);
  out.writeln("shape =", stress.sizes());
  for (int i = 0; i < 3; ++i)
    out.writeln("mu =", mu.select(0, i).items<double>(), " stress =", stress.select(0, i).items<double>());
}
```

Output

```text
shape = [3, 3]
mu = [10.000]  stress = [3.009, 9.208, 19.350]
mu = [40.000]  stress = [12.036, 36.831, 77.400]
mu = [160.000]  stress = [48.145, 147.323, 309.600]
```
<!-- /example -->

## See Also

- [`tis::mooney_rivlin`](mooney_rivlin.md) adds a second invariant.
- [`tis::uniaxial_stress`](uniaxial_stress.md) gives the stress.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="mooney_rivlin.html">
    <span class="label">Next</span>
    <span class="title">mooney_rivlin</span>
  </a>
</div>
<!-- apiref:nav:end -->
