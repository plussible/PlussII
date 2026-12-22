# `tis::simple_shear`

[Back to Soft tissue mechanics](../tissue.md)

The shear and normal stress differences of an incompressible isotropic material in simple shear.

## Signature

```cpp
tis::Shear tis::simple_shear(
    const tis::Isotropic& m,
    const pluss::Series& gamma);
```

## What It Does

Shears a block by the amount `gamma`, the displacement of the top face per unit height. The shear stress is `2 gamma (W1 + W2)` and the first normal stress difference `2 gamma^2 (W1 + W2)`: a nonlinear material develops normal stresses in shear (the Poynting effect). For the neo-Hookean model they are `mu gamma` and `mu gamma^2`.

## Parameters

`m`
: A model from the constructors of this page set.

`gamma`
: Amount of shear, any sign; the shear stress is odd in `gamma`, the normal difference even.

## Returns

`tis::Shear` with fields:

| Field | Type | Meaning |
|---|---|---|
| `shear_stress` | `Series` | The shear stress `sigma_12`. |
| `normal_difference` | `Series` | The normal stress difference `sigma_11 - sigma_22`. |

## Errors

None are raised.

## Practical Examples

### Example 1

Neo-Hookean: `sigma_12 = mu gamma` and `sigma_11 - sigma_22 = mu gamma^2`.

<!-- example: natsci/reference/tissue/simple_shear_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto gamma = pluss::make_series({-0.5, 0.0, 0.25, 0.5, 1.0});
  const auto s = tis::simple_shear(tis::neo_hookean(40.0), gamma);
  out.writeln("gamma  =", gamma.items<double>());
  out.writeln("shear  =", s.shear_stress.items<double>());
  out.writeln("normal =", s.normal_difference.items<double>());
}
```

Output

```text
gamma  = [-0.5000, 0.0000, 0.2500, 0.5000, 1.0000]
shear  = [-20.0000, 0.0000, 10.0000, 20.0000, 40.0000]
normal = [10.0000, 0.0000, 2.5000, 10.0000, 40.0000]
```
<!-- /example -->

### Example 2

A stiffening material: the shear stress of the Fung model rises faster than linearly, and the secant modulus grows with the amount of shear.

<!-- example: natsci/reference/tissue/simple_shear_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto gamma = pluss::make_series({0.1, 0.4, 0.8, 1.2});
  const auto s = tis::simple_shear(tis::fung(10.0, 2.0), gamma);
  out.writeln("shear stress   =", s.shear_stress.items<double>());
  out.writeln("secant modulus =", s.shear_stress.div(gamma).items<double>());
}
```

Output

```text
shear stress   = [2.040, 11.017, 57.546, 427.543]
secant modulus = [20.404, 27.543, 71.933, 356.285]
```
<!-- /example -->

### Example 3

The ratio of the two stresses is the amount of shear for every model: `(sigma_11 - sigma_22) / sigma_12 = gamma`.

<!-- example: natsci/reference/tissue/simple_shear_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto gamma = pluss::make_series({0.2, 0.6, 1.0});
  for (const auto &model : {tis::neo_hookean(40.0), tis::mooney_rivlin(15.0, 5.0), tis::yeoh(20.0, -2.0, 0.3)}) {
    const auto s = tis::simple_shear(model, gamma);
    out.writeln("ratio =", s.normal_difference.div(s.shear_stress).items<double>());
  }
}
```

Output

```text
ratio = [0.200000, 0.600000, 1.000000]
ratio = [0.200000, 0.600000, 1.000000]
ratio = [0.200000, 0.600000, 1.000000]
```
<!-- /example -->

## See Also

- [`tis::uniaxial_stress`](uniaxial_stress.md) and [`tis::equibiaxial_stress`](equibiaxial_stress.md) are the other deformations.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="equibiaxial_stress.html">
    <span class="label">Previous</span>
    <span class="title">equibiaxial_stress</span>
  </a>
  <a class="next-link" href="ogden_uniaxial.html">
    <span class="label">Next</span>
    <span class="title">ogden_uniaxial</span>
  </a>
</div>
<!-- apiref:nav:end -->
