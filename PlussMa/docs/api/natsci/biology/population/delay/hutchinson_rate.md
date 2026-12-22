# `delay::hutchinson_rate`

[Back to Delay models](../delay.md)

The growth rate of a population whose self-limitation acts through its density one delay ago.

## Signature

```cpp
pluss::Series delay::hutchinson_rate(
    const pluss::Series& n,
    const pluss::Series& n_delayed,
    const Coeff& r,
    const Coeff& k);
```

## What It Does

Evaluates the delayed logistic right-hand side

```{math}
\frac{dN}{dt} = r\,N(t)\left(1 - \frac{N(t-\tau)}{K}\right).
```

The function is one evaluation of that formula, with no stepping: pass the current density and the density one delay ago, and it returns the rate. It is the right-hand side you hand to `delay::integrate`. Growth is proportional to the present population, but crowding is felt only through the past population, so a large past density can drive the rate negative even while the population is small.

## Parameters

`n`
: Current density `N(t)`. Any shape; every other argument broadcasts against it.

`n_delayed`
: Density one delay earlier, `N(t - tau)`. The delay itself does not appear: the caller supplies the value that belongs to it.

`r`
: Intrinsic growth rate. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane. A `Series` is converted to the dtype and platform of the density it is combined with. Larger `r` scales the whole rate.

`k`
: Carrying capacity. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane. A `Series` is converted to the dtype and platform of the density it is combined with. The rate is zero when `n_delayed` equals `k`, and negative above it.

## Returns

A `Series` with the shape and dtype of `n`, holding `r n (1 - n_delayed / k)` for every element.

## Errors

The function checks nothing: a zero `k` gives non-finite values, as the formula does.

## Practical Examples

### Example 1

Rates at the equilibrium and below it, with the present and delayed densities equal.

<!-- example: natsci/reference/delay/hutchinson_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // r = 1, K = 10: the growth rate of N(t) when the delayed density equals the present one.
  const auto n = pluss::make_series({2.0, 5.0, 10.0});
  out.writeln("N = N_delayed =", n.items<double>());
  out.writeln("rate          =", delay::hutchinson_rate(n, n, 1.0, 10.0).items<double>());
}
```

Output

```text
N = N_delayed = [2.0000, 5.0000, 10.0000]
rate          = [1.6000, 2.5000, 0.0000]
```
<!-- /example -->

### Example 2

One present density against three delayed densities: growth slows as the past density rises and reverses above `K`.

<!-- example: natsci/reference/delay/hutchinson_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // The same population N = 5 against three delayed densities: a larger past density slows growth, and above K it reverses it.
  const auto n = pluss::make_series({5.0, 5.0, 5.0});
  const auto n_delayed = pluss::make_series({0.0, 10.0, 15.0});
  out.writeln("N_delayed =", n_delayed.items<double>());
  out.writeln("rate      =", delay::hutchinson_rate(n, n_delayed, 1.0, 10.0).items<double>());
}
```

Output

```text
N_delayed = [0.0000, 10.0000, 15.0000]
rate      = [5.0000, 0.0000, -2.5000]
```
<!-- /example -->

### Example 3

Per-lane growth rates and carrying capacities passed as `Series`.

<!-- example: natsci/reference/delay/hutchinson_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // Series coefficients give every lane its own growth rate and carrying capacity.
  const auto n = pluss::make_series({1.0, 1.0, 1.0});
  const auto r = pluss::make_series({0.5, 1.0, 2.0});
  const auto k = pluss::make_series({4.0, 10.0, 100.0});
  out.writeln("r    =", r.items<double>());
  out.writeln("K    =", k.items<double>());
  out.writeln("rate =", delay::hutchinson_rate(n, n, r, k).items<double>());
}
```

Output

```text
r    = [0.5000, 1.0000, 2.0000]
K    = [4.0000, 10.0000, 100.0000]
rate = [0.3750, 0.9000, 1.9800]
```
<!-- /example -->

## See Also

- [`delay::integrate`](integrate.md) steps the equation forward in time.
- [`delay::hutchinson_critical_delay`](hutchinson_critical_delay.md) gives the delay at which the equilibrium becomes unstable.
- [`delay::nicholson_rate`](nicholson_rate.md) is the delayed-birth counterpart.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="nicholson_rate.html">
    <span class="label">Next</span>
    <span class="title">nicholson_rate</span>
  </a>
</div>
<!-- apiref:nav:end -->
