# `growth::logistic`

[Back to Growth laws](../growth.md)

The closed-form solution of logistic growth to a carrying capacity.

## Signature

```cpp
pluss::Series growth::logistic(
    const pluss::Series& n0,
    const Coeff& r,
    const Coeff& k,
    const Coeff& t);
```

## What It Does

Logistic growth slows as the density approaches the carrying capacity `K`. The differential equation `dn/dt = r n (1 - n/K)` has the solution

```{math}
n(t) = \frac{K}{1 + \dfrac{K - n_0}{n_0}\, e^{-r t}}.
```

Call it for the density at time `t` directly, without stepping through time. The curve is S-shaped from below `K` and decays monotonically to `K` from above; the density never crosses `K`. Raising `r` makes the approach faster, and `k` sets the level the density settles at.

## Parameters

`n0`
: Initial densities, strictly positive. Any shape; the result has the same shape.

`r`
: Intrinsic growth rate. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with. A negative `r` drives the density away from `K` towards zero.

`k`
: Carrying capacity, finite and strictly positive. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

`t`
: Elapsed time. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane; a `Series` is converted to the dtype and platform of the argument it is combined with.

## Returns

A `Series` shaped like `n0` holding `n(t)`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `n0` is not strictly positive, when `k` is not finite and strictly positive, or when a value is not a real floating dtype. The message names the argument.

## Practical Examples

### Example 1

A start below the capacity: the curve rises in an S shape towards `K = 10`.

<!-- example: natsci/reference/growth/logistic_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto t = pluss::make_series({0.0, 1.0, 2.0, 4.0, 8.0, 16.0});
  const auto n0 = t.mul(0.0).add(1.0);
  out.writeln("t =", t.items<double>());
  out.writeln("n =", growth::logistic(n0, 0.7, 10.0, t).items<double>());
}
```

Output

```text
t = [0.000000, 1.000000, 2.000000, 4.000000, 8.000000, 16.000000]
n = [1.000000, 1.828398, 3.106195, 6.462910, 9.677912, 9.998769]
```
<!-- /example -->

### Example 2

Starts below and above the capacity both settle at `K`: three starting densities at `t = 3` and at `t = 40`.

<!-- example: natsci/reference/growth/logistic_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({0.5, 5.0, 20.0});
  out.writeln("n0   =", n0.items<double>());
  out.writeln("n(3) =", growth::logistic(n0, 0.7, 10.0, 3.0).items<double>());
  out.writeln("n(40) =", growth::logistic(n0, 0.7, 10.0, 40.0).items<double>());
}
```

Output

```text
n0   = [0.500000, 5.000000, 20.000000]
n(3) = [3.006007, 8.909032, 10.652216]
n(40) = [10.000000, 10.000000, 10.000000]
```
<!-- /example -->

### Example 3

The closed form satisfies the differential equation: a central difference of `n(t)` matches `r n (1 - n/K)`.

<!-- example: natsci/reference/growth/logistic_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const double r = 0.7, k = 10.0, h = 1e-5;
  const auto n0 = pluss::make_series({1.0, 2.0, 4.0});
  const auto t = pluss::make_series({1.5, 1.5, 1.5});
  const auto n = growth::logistic(n0, r, k, t);
  const auto slope = growth::logistic(n0, r, k, t.add(h)).sub(growth::logistic(n0, r, k, t.sub(h))).div(2.0 * h);
  const auto rate = n.mul(r).mul(n.div(k).neg().add(1.0));
  out.writeln("|slope - rate| =", slope.sub(rate).abs().items<double>());
}
```

Output

```text
|slope - rate| = [2.618e-12, 5.206e-11, 2.811e-11]
```
<!-- /example -->

### Example 4

Invalid input is reported as `pluss::Error`: a non-positive carrying capacity.

<!-- example: natsci/reference/growth/logistic_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    growth::logistic(pluss::make_series({1.0}), 0.7, -1.0, 2.0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: logistic: carrying capacity must be finite and strictly positive
```
<!-- /example -->

## See Also

- [`growth::exponential`](exponential.md) is the unlimited limit as `K` grows.
- [`growth::gompertz`](gompertz.md) is the asymmetric alternative.
- [`growth::theta_logistic_rate`](theta_logistic_rate.md) generalises the crowding term.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="exponential.html">
    <span class="label">Previous</span>
    <span class="title">exponential</span>
  </a>
  <a class="next-link" href="gompertz.html">
    <span class="label">Next</span>
    <span class="title">gompertz</span>
  </a>
</div>
<!-- apiref:nav:end -->
