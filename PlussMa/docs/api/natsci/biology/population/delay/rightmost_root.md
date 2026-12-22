# `delay::rightmost_root`

[Back to Delay models](../delay.md)

The rightmost root of the characteristic equation of a linear delay equation.

## Signature

```cpp
delay::Root delay::rightmost_root(
    const pluss::Series& a,
    const pluss::Series& b,
    const pluss::Series& tau);
```

## What It Does

For `x'(t) = -a x(t) - b x(t - tau)` the equilibrium is stable when every root of

```{math}
\lambda + a + b\,e^{-\lambda\tau} = 0
```

has negative real part. The roots are `lambda_k = -a + W_k(-b tau e^{a tau}) / tau`, and the rightmost one comes from the principal branch `W0`. This function evaluates it exactly, for any number of lanes at once. Its real part decides stability and its imaginary part is the angular frequency of the oscillation at onset, so a sweep over `tau` shows the Hopf boundary directly.

## Parameters

`a`
: Instantaneous damping coefficient. Real.

`b`
: Delayed coefficient. Real; positive values are the delayed negative feedback that causes oscillation.

`tau`
: Delay, positive. All three arguments broadcast against each other.

## Returns

A `delay::Root` with two `Series` fields:

| Field | Type | Meaning |
|---|---|---|
| `re` | `Series` | Real part of the rightmost root. Negative means stable, positive unstable, zero is the Hopf boundary. |
| `im` | `Series` | Imaginary part, taken non-negative (roots come in conjugate pairs). |

## Errors

None are raised. A zero `tau` gives non-finite values.

## Practical Examples

### Example 1

The Hopf point: with `a = 0` and `b tau = pi / 2` the root is exactly `i pi / 2`.

<!-- example: natsci/reference/delay/rightmost_root_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  // lambda + a + b e^{-lambda tau} = 0 with a = 0, b = pi/2, tau = 1: the root is exactly i pi/2, so the equilibrium sits on the stability boundary.
  const auto root = delay::rightmost_root(pluss::make_series({0.0}), pluss::make_series({std::numbers::pi / 2.0}), pluss::make_series({1.0}));
  out.writeln("|real part|    =", root.re.abs().items<double>());
  out.writeln("imaginary part =", root.im.items<double>(), " pi/2 =", std::numbers::pi / 2.0);
}
```

Output

```text
|real part|    = [0.00000000]
imaginary part = [1.57079633]  pi/2 = 1.57079633
```
<!-- /example -->

### Example 2

Three lanes with different coefficients, each root checked against the characteristic equation and classified as stable or unstable.

<!-- example: natsci/reference/delay/rightmost_root_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  // Three lanes at once. A negative real part means the equilibrium is stable; each root is checked against the characteristic equation.
  const auto a = pluss::make_series({0.0, 0.0, 1.0});
  const auto b = pluss::make_series({1.0, 2.0, 2.0});
  const auto tau = pluss::make_series({1.0, 1.0, 0.5});
  const auto root = delay::rightmost_root(a, b, tau);
  const auto lambda = pluss::series::complex(root.re, root.im);
  const auto residual = lambda.add(a).add(lambda.mul(tau).neg().exp().mul(b)).abs();
  out.writeln("Re lambda =", root.re.items<double>());
  out.writeln("Im lambda =", root.im.items<double>());
  out.writeln("stable    =", root.re.lt(0.0).items<bool>());
  out.writeln("residual  =", residual.items<double>());
}
```

Output

```text
Re lambda = [-0.31813151, 0.17281600, -0.93101866]
Im lambda = [1.33723570, 1.67368641, 3.18490358]
stable    = [true, false, true]
residual  = [0.00000000, 0.00000000, 0.00000000]
```
<!-- /example -->

### Example 3

A sweep over the delay for `x' = -x(t - tau)`: the real part is negative below `pi / 2`, zero at it and positive above.

<!-- example: natsci/reference/delay/rightmost_root_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Sweep the delay for x' = -x(t - tau): stable until tau = pi/2, where the real part crosses zero.
  const auto tau = pluss::make_series({0.5, 1.0, 1.5, std::numbers::pi / 2.0, 1.8, 2.5});
  const auto zeros = tau.mul(0.0);
  const auto root = delay::rightmost_root(zeros, zeros.add(1.0), tau);
  out.writeln("tau =", tau.items<double>());
  out.writeln("Im  =", root.im.items<double>());
  out.print_defaults(PrintOptions{}.sci(3));
  out.writeln("Re  =", root.re.items<double>());
}
```

Output

```text
tau = [0.500000, 1.000000, 1.500000, 1.570796, 1.800000, 2.500000]
Im  = [1.540224, 1.337236, 1.033096, 1.000000, 0.905752, 0.703414]
Re  = [-1.588e+00, -3.181e-01, -2.186e-02, -1.516e-17, 5.401e-02, 1.336e-01]
```
<!-- /example -->

## See Also

- [`delay::lambert_w0_complex`](lambert_w0_complex.md) is the function it is built on.
- [`delay::hutchinson_critical_delay`](hutchinson_critical_delay.md) is the threshold for the nonlinear delayed logistic.
- [`delay::integrate`](integrate.md) shows the same oscillation in the time domain.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lambert_w0_complex.html">
    <span class="label">Previous</span>
    <span class="title">lambert_w0_complex</span>
  </a>
  <a class="next-link" href="integrate.html">
    <span class="label">Next</span>
    <span class="title">integrate</span>
  </a>
</div>
<!-- apiref:nav:end -->
