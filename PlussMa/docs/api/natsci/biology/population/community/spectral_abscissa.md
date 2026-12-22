# `com::spectral_abscissa`

[Back to Community ecology](../community.md)

The largest real part of the eigenvalues of a matrix, the stability measure of a community.

## Signature

```cpp
pluss::Series com::spectral_abscissa(
    const pluss::Series& a,
    int squarings = 40);
```

## What It Does

A linearised community is stable when every eigenvalue of its matrix has negative real part. The spectral abscissa `max Re(lambda)` is that largest real part. It is computed without an eigensolver as `ln rho(exp(A))`, with the matrix exponential and Gelfand's formula for the spectral radius, so a whole batch of matrices is handled at once.

## Parameters

`a`
: Square matrices `[..., S, S]`.

`squarings`
: Repeated squarings of Gelfand's formula. The default 40 is ample; fewer give a rougher estimate for matrices whose eigenvalues are close in modulus after exponentiation.

## Returns

A `Series` of shape `[...]`: negative for a stable community, positive for an unstable one.

## Errors

None are raised.

## Practical Examples

### Example 1

A diagonal matrix: the abscissa is the largest diagonal entry.

<!-- example: natsci/reference/community/spectral_abscissa_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({-1.0, 0.0, 0.0, -2.0}).reshape({2, 2});
  out.writeln("abscissa =", com::spectral_abscissa(a).item<double>(), " exact -1");
}
```

Output

```text
abscissa = -1.000000  exact -1
```
<!-- /example -->

### Example 2

A two-by-two matrix with a closed form: `(tr + sqrt(tr^2 - 4 det)) / 2` for real eigenvalues. Three matrices at once, one of them unstable.

<!-- example: natsci/reference/community/spectral_abscissa_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto a = pluss::make_series({-1.0, 2.0, 0.5, -2.0,   -1.0, 0.5, 0.5, -2.0,   -1.0, 3.0, 3.0, -2.0}).reshape({3, 2, 2});
  const auto tr = a.select(1, 0).select(1, 0).add(a.select(1, 1).select(1, 1));
  const auto det = a.select(1, 0).select(1, 0).mul(a.select(1, 1).select(1, 1)).sub(a.select(1, 0).select(1, 1).mul(a.select(1, 1).select(1, 0)));
  out.writeln("abscissa =", com::spectral_abscissa(a).items<double>());
  out.writeln("exact    =", tr.add(tr.square().sub(det.mul(4.0)).sqrt()).mul(0.5).items<double>());
}
```

Output

```text
abscissa = [-0.38196601, -0.79289322, 1.54138127]
exact    = [-0.38196601, -0.79289322, 1.54138127]
```
<!-- /example -->

### Example 3

Complex eigenvalues: a rotation with damping `-0.3` has eigenvalues `-0.3 +/- i`, so the abscissa is `-0.3` however fast it oscillates.

<!-- example: natsci/reference/community/spectral_abscissa_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({-0.3, 1.0, -1.0, -0.3}).reshape({2, 2});
  out.writeln("abscissa =", com::spectral_abscissa(a).item<double>(), " exact -0.3");
}
```

Output

```text
abscissa = -0.300000  exact -0.3
```
<!-- /example -->

## See Also

- [`com::random_community`](random_community.md) generates test matrices.
- [`com::invasion_growth_rate`](invasion_growth_rate.md) is the other stability question: whether a species can enter.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="random_community.html">
    <span class="label">Next</span>
    <span class="title">random_community</span>
  </a>
</div>
<!-- apiref:nav:end -->
