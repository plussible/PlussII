# `delay::nicholson_rate`

[Back to Delay models](../delay.md)

The rate of a population whose births depend on the density one delay ago and are limited at high density.

## Signature

```cpp
pluss::Series delay::nicholson_rate(
    const pluss::Series& n,
    const pluss::Series& n_delayed,
    const Coeff& death,
    const Coeff& production,
    const Coeff& scale);
```

## What It Does

Evaluates the blowfly equation right-hand side

```{math}
\frac{dN}{dt} = -d\,N(t) + P\,N(t-\tau)\,e^{-N(t-\tau)/N_0}.
```

Deaths act on the present population; births come from the delayed one and peak at the delayed density `N_0`, then fall because crowding past that point lowers fertility. That hump shape is what lets the model oscillate. Use it with `delay::integrate`, or evaluate it on a grid to see where births and deaths balance.

## Parameters

`n`
: Current density `N(t)`.

`n_delayed`
: Density one delay earlier, `N(t - tau)`. Any shape; all other arguments broadcast against `n`.

`death`
: Per-capita death rate `d`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane. A `Series` is converted to the dtype and platform of the density it is combined with.

`production`
: Peak birth rate `P`. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane. A `Series` is converted to the dtype and platform of the density it is combined with. The equilibrium is positive only when `production` exceeds `death`.

`scale`
: Density `N_0` at which births per individual are largest. A `Coeff` is either a plain number, used for every lane, or a `Series` with one value per lane. A `Series` is converted to the dtype and platform of the density it is combined with. It also multiplies the equilibrium density.

## Returns

A `Series` with the shape and dtype of `n`, holding `-death n + production n_delayed exp(-n_delayed / scale)`.

## Errors

The function checks nothing: a zero `scale` gives non-finite values.

## Practical Examples

### Example 1

The rate at the equilibrium density, where births and deaths balance.

<!-- example: natsci/reference/delay/nicholson_rate_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // death 0.2, production 1.0, scale 1.0: the equilibrium is N* = ln(5), where birth and death balance and the rate is zero.
  const double star = delay::nicholson_equilibrium(0.2, 1.0, 1.0);
  const auto n = pluss::make_series({star});
  const auto rate = delay::nicholson_rate(n, n, 0.2, 1.0, 1.0).items<double>();
  std::cout << "N* = " << star << "  rate at N* = " << std::abs(rate[0]) << "\n";
}
```

Output

```text
N* = 1.609438  rate at N* = 0.000000
```
<!-- /example -->

### Example 2

The hump-shaped birth term: one present density against delayed densities from empty to crowded.

<!-- example: natsci/reference/delay/nicholson_rate_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // Births depend on the delayed density only: with N = 1 fixed, a few delayed densities show the hump-shaped birth term P N_d exp(-N_d / N0).
  const auto n = pluss::make_series({1.0, 1.0, 1.0, 1.0});
  const auto n_delayed = pluss::make_series({0.0, 1.0, 2.0, 6.0});
  const auto rate = delay::nicholson_rate(n, n_delayed, 0.2, 1.0, 1.0).items<double>();
  const auto past = n_delayed.items<double>();
  for (std::size_t i = 0; i < rate.size(); ++i)
    std::cout << "N_delayed = " << past[i] << "  rate = " << rate[i] << "\n";
}
```

Output

```text
N_delayed = 0.000000  rate = -0.200000
N_delayed = 1.000000  rate = 0.167879
N_delayed = 2.000000  rate = 0.070671
N_delayed = 6.000000  rate = -0.185127
```
<!-- /example -->

### Example 3

Per-lane death rates passed as a `Series`.

<!-- example: natsci/reference/delay/nicholson_rate_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // Per-lane coefficients: three lanes with different death rates, same production and scale, all at N = N_delayed = 1.
  const auto n = pluss::make_series({1.0, 1.0, 1.0});
  const auto death = pluss::make_series({0.1, 0.5, 1.0});
  const auto rate = delay::nicholson_rate(n, n, death, 2.0, 1.5).items<double>();
  for (std::size_t i = 0; i < rate.size(); ++i)
    std::cout << "death = " << death.items<double>()[i] << "  rate = " << rate[i] << "\n";
}
```

Output

```text
death = 0.100000  rate = 0.926834
death = 0.500000  rate = 0.526834
death = 1.000000  rate = 0.026834
```
<!-- /example -->

## See Also

- [`delay::nicholson_equilibrium`](nicholson_equilibrium.md) gives the density at which this rate is zero.
- [`delay::integrate`](integrate.md) steps the equation forward in time.
- [`delay::hutchinson_rate`](hutchinson_rate.md) is the delayed-crowding counterpart.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hutchinson_rate.html">
    <span class="label">Previous</span>
    <span class="title">hutchinson_rate</span>
  </a>
  <a class="next-link" href="hutchinson_critical_delay.html">
    <span class="label">Next</span>
    <span class="title">hutchinson_critical_delay</span>
  </a>
</div>
<!-- apiref:nav:end -->
