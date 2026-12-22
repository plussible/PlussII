# `growth::theta_logistic_rate`

[Back to Growth laws](../growth.md)

The growth rate `dn/dt` of the theta-logistic model, `r n (1 - (n/K)^theta)`.

## Signature

```cpp
pluss::Series growth::theta_logistic_rate(
    const pluss::Series& n,
    const Coeff& r,
    const Coeff& k,
    const Coeff& theta);
```

## What It Does

The theta-logistic model bends the crowding term with an exponent `theta`:

```{math}
\frac{dn}{dt} = r\, n \left[1 - \left(\frac{n}{K}\right)^{\theta}\right].
```

With `theta = 1` it is the ordinary logistic rate. A `theta` below 1 makes the per-capita rate fall quickly at low density, and a `theta` above 1 keeps it near `r` until the density is close to `K`. The function returns the rate at the given densities, for use as the right-hand side of an integrator; the rate is zero at `n = K` and at `n = 0`.

## Parameters

`n`
: Current densities. Any shape; the result has the same shape.

`r`
: Intrinsic growth rate. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`k`
: Carrying capacity, finite and strictly positive. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`theta`
: Shape exponent, finite and strictly positive. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with. Larger values flatten the curve of the per-capita rate until `n` nears `K`.

## Returns

A `Series` shaped like `n` holding `dn/dt`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `k` or `theta` is not finite and strictly positive, naming the argument.

## Practical Examples

### Example 1

With `theta = 1` the rate is the logistic rate `r n (1 - n/K)`; the rate peaks at `K / 2`.

<!-- example: natsci/reference/growth/theta_logistic_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n = pluss::make_series({1.0, 2.5, 5.0, 7.5, 10.0});
  out.writeln("n    =", n.items<double>());
  out.writeln("rate =", growth::theta_logistic_rate(n, 0.7, 10.0, 1.0).items<double>());
  out.writeln("r n (1 - n/K) =", n.mul(0.7).mul(n.div(10.0).neg().add(1.0)).items<double>());
}
```

Output

```text
n    = [1.0000, 2.5000, 5.0000, 7.5000, 10.0000]
rate = [0.6300, 1.3125, 1.7500, 1.3125, 0.0000]
r n (1 - n/K) = [0.6300, 1.3125, 1.7500, 1.3125, 0.0000]
```
<!-- /example -->

### Example 2

The effect of `theta` at half the capacity: a larger exponent keeps the rate closer to `r n`.

<!-- example: natsci/reference/growth/theta_logistic_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto theta = pluss::make_series({0.25, 0.5, 1.0, 2.0, 4.0});
  const auto n = theta.mul(0.0).add(5.0);
  out.writeln("theta =", theta.items<double>());
  out.writeln("rate  =", growth::theta_logistic_rate(n, 0.7, 10.0, theta).items<double>(), " (r n = 3.5)");
}
```

Output

```text
theta = [0.2500, 0.5000, 1.0000, 2.0000, 4.0000]
rate  = [0.5569, 1.0251, 1.7500, 2.6250, 3.2812]  (r n = 3.5)
```
<!-- /example -->

### Example 3

Stepping the rate forward with Euler's method approaches the carrying capacity; the whole population vector is advanced at once.

<!-- example: natsci/reference/growth/theta_logistic_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  auto n = pluss::make_series({1.0, 4.0, 14.0});
  const double dt = 0.05;
  for (int step = 0; step < 400; ++step)
    n = n.add(growth::theta_logistic_rate(n, 0.7, 10.0, 2.0).mul(dt));
  out.writeln("n(20) =", n.items<double>(), " (K = 10)");
}
```

Output

```text
n(20) = [10.0000, 10.0000, 10.0000]  (K = 10)
```
<!-- /example -->

### Example 4

A non-positive `theta` is rejected.

<!-- example: natsci/reference/growth/theta_logistic_rate_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    growth::theta_logistic_rate(pluss::make_series({1.0}), 0.7, 10.0, 0.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: theta_logistic: theta must be finite and strictly positive
```
<!-- /example -->

## See Also

- [`growth::logistic`](logistic.md) is the closed form for `theta = 1`.
- [`growth::gompertz`](gompertz.md) is the limit of `theta` towards zero after rescaling `r`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="gompertz.html">
    <span class="label">Previous</span>
    <span class="title">gompertz</span>
  </a>
</div>
<!-- apiref:nav:end -->
