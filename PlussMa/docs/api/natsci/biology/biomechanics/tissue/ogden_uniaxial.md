# `tis::ogden_uniaxial`

[Back to Soft tissue mechanics](../tissue.md)

Uniaxial stress of an Ogden material from its principal-stretch terms.

## Signature

```cpp
pluss::Series tis::ogden_uniaxial(
    const pluss::Series& lambda,
    const pluss::Series& mu,
    const pluss::Series& alpha);
```

## What It Does

The Ogden model `W = sum_p (mu_p / alpha_p)(l1^alpha_p + l2^alpha_p + l3^alpha_p - 3)` is written in the principal stretches, with one term per pair `(mu_p, alpha_p)`. In uniaxial tension the stress is `sum_p mu_p (lambda^alpha_p - lambda^(-alpha_p / 2))`. A few terms fit the full tensile range of a soft tissue. The small-strain shear modulus is `(1/2) sum_p mu_p alpha_p`.

## Parameters

`lambda`
: Stretch ratios `[...]`, positive.

`mu`, `alpha`
: The terms `[P]`. The `alpha` values may be positive or negative; large positive values stiffen strongly at large stretch.

## Returns

A `Series` shaped like `lambda`.

## Errors

None are raised.

## Practical Examples

### Example 1

One term with `alpha = 2` is the neo-Hookean model: the stresses agree.

<!-- example: natsci/reference/tissue/ogden_uniaxial_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto lambda = pluss::make_series({1.1, 1.5, 2.0});
  const auto ogden = tis::ogden_uniaxial(lambda, pluss::make_series({40.0}), pluss::make_series({2.0}));
  const auto neo = tis::uniaxial_stress(tis::neo_hookean(40.0), lambda);
  out.writeln("largest difference =", ogden.sub(neo).abs().amax().item<double>());
}
```

Output

```text
largest difference = 0.00e+00
```
<!-- /example -->

### Example 2

A three-term fit with a stiffening exponent: against the neo-Hookean model with the same initial modulus it is softer at moderate stretch and then stiffens steeply, closing most of the gap by stretch 5.

<!-- example: natsci/reference/tissue/ogden_uniaxial_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto mu = pluss::make_series({1.5, 0.004, -0.02}), alpha = pluss::make_series({1.3, 5.0, -2.0});
  const auto lambda = pluss::make_series({1.1, 1.5, 2.0, 3.0, 5.0});
  const double mu0 = 0.5 * mu.mul(alpha).sum().item<double>();
  out.writeln("initial shear modulus =", mu0);
  out.writeln("Ogden       =", tis::ogden_uniaxial(lambda, mu, alpha).items<double>());
  out.writeln("neo-Hookean =", tis::uniaxial_stress(tis::neo_hookean(mu0), lambda).items<double>());
}
```

Output

```text
initial shear modulus = 1.005
Ogden       = [0.297, 1.439, 2.900, 6.552, 24.227]
neo-Hookean = [0.302, 1.591, 3.518, 8.710, 24.924]
```
<!-- /example -->

### Example 3

Lanes: the shape follows the stretches. A grid of 2 x 3 stretches gives stresses of shape `[2, 3]`, and the small-strain slope is three times the shear modulus.

<!-- example: natsci/reference/tissue/ogden_uniaxial_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace tis = pluss::subsp::natsci::biology::biomechanics::tissue;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto mu = pluss::make_series({1.5, 0.004}), alpha = pluss::make_series({1.3, 5.0});
  const auto lambda = pluss::make_series({1.1, 1.2, 1.3, 1.4, 1.5, 1.6}).reshape({2, 3});
  out.writeln("shape =", tis::ogden_uniaxial(lambda, mu, alpha).sizes());
  const double mu0 = 0.5 * mu.mul(alpha).sum().item<double>();
  out.writeln("slope near 1 =", tis::ogden_uniaxial(pluss::make_series({1.0001}), mu, alpha).items<double>()[0] / 1e-4, " 3 mu0 =", 3.0 * mu0);
}
```

Output

```text
shape = [2, 3]
slope near 1 = 2.955  3 mu0 = 2.955
```
<!-- /example -->

## See Also

- [`tis::neo_hookean`](neo_hookean.md) is the one-term case `alpha = 2`.
- [`tis::uniaxial_stress`](uniaxial_stress.md) is the form in the invariants.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="simple_shear.html">
    <span class="label">Previous</span>
    <span class="title">simple_shear</span>
  </a>
  <a class="next-link" href="artery_stresses.html">
    <span class="label">Next</span>
    <span class="title">artery_stresses</span>
  </a>
</div>
<!-- apiref:nav:end -->
