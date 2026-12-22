# `par::spectral_radius`

[Back to Host-parasitoid models](../parasitoid.md)

The modulus of the dominant eigenvalue of a two-by-two matrix.

## Signature

```cpp
pluss::Series par::spectral_radius(
    const pluss::Series& a);
```

## What It Does

For a real `2 x 2` matrix with trace `tr` and determinant `det`, the eigenvalues solve `x^2 - tr x + det = 0`. If the discriminant is nonnegative the dominant modulus is `(|tr| + sqrt(tr^2 - 4 det)) / 2`; otherwise the eigenvalues are a complex pair of modulus `sqrt(det)`. The result is below 1 exactly when the fixed point the matrix came from is locally stable.

## Parameters

`a`
: Real matrices `[..., 2, 2]`.

## Returns

A `Series` `[...]` of the dominant eigenvalue moduli.

## Errors

None are raised.

## Practical Examples

### Example 1

A diagonal matrix, an upper triangular one and a rotation: moduli 0.8, 0.6 and 0.9.

<!-- example: natsci/reference/parasitoid/spectral_radius_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({0.5, 0.0, 0.0, -0.8,   0.6, 1.0, 0.0, 0.2,   0.0, -0.9, 0.9, 0.0}).reshape({3, 2, 2});
  out.writeln("radius =", par::spectral_radius(a).items<double>());
}
```

Output

```text
radius = [0.800000, 0.600000, 0.900000]
```
<!-- /example -->

### Example 2

A complex pair: a rotation by 40 degrees scaled by 1.05 has eigenvalues of modulus 1.05, which the radius reports.

<!-- example: natsci/reference/parasitoid/spectral_radius_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double theta = 40.0 * std::numbers::pi / 180.0;
  const auto a = pluss::make_series({std::cos(theta), -std::sin(theta), std::sin(theta), std::cos(theta)}).reshape({2, 2}).mul(1.05);
  out.writeln("radius =", par::spectral_radius(a).item<double>());
}
```

Output

```text
radius = 1.050000
```
<!-- /example -->

### Example 3

A negative dominant eigenvalue: `[[-1.2, 0], [0, 0.3]]` has radius 1.2, so the sign does not matter for stability.

<!-- example: natsci/reference/parasitoid/spectral_radius_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({-1.2, 0.0, 0.0, 0.3}).reshape({2, 2});
  out.writeln("radius =", par::spectral_radius(a).item<double>());
}
```

Output

```text
radius = 1.200000
```
<!-- /example -->

## See Also

- [`par::jacobian`](jacobian.md) produces the matrix at a fixed point.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="jacobian.html">
    <span class="label">Previous</span>
    <span class="title">jacobian</span>
  </a>
  <a class="next-link" href="ring_step.html">
    <span class="label">Next</span>
    <span class="title">ring_step</span>
  </a>
</div>
<!-- apiref:nav:end -->
