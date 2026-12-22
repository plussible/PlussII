# `delay::nicholson_equilibrium`

[Back to Delay models](../delay.md)

The positive equilibrium density of the delayed-birth blowfly model.

## Signature

```cpp
double delay::nicholson_equilibrium(
    double death,
    double production,
    double scale);
```

## What It Does

Setting `N' = 0` with `N = N(t - tau)` in the blowfly equation gives `d = P exp(-N / N_0)`, so

```{math}
N^* = N_0 \ln\frac{P}{d}.
```

The equilibrium does not depend on the delay. It is positive only when `production > death`; at or below that the population has no positive equilibrium and dies out. Use it as an initial history, or as the level around which to measure oscillations.

## Parameters

`death`
: Per-capita death rate `d`, positive.

`production`
: Peak birth rate `P`.

`scale`
: Density `N_0` of peak births; multiplies the result.

## Returns

`scale * log(production / death)` as a `double`.

## Errors

None. A non-positive `death` or `production` gives a non-finite value or a not-a-number.

## Practical Examples

### Example 1

The closed form for a simple case.

<!-- example: natsci/reference/delay/nicholson_equilibrium_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // N* = scale * ln(production / death): production 2, death 0.5, scale 1 gives ln 4.
  std::cout << delay::nicholson_equilibrium(0.5, 2.0, 1.0) << "  ln 4 = " << std::log(4.0) << "\n";
}
```

Output

```text
1.386294  ln 4 = 1.386294
```
<!-- /example -->

### Example 2

Production swept from below the death rate to well above it: the equilibrium is negative, then zero at equality, then grows only logarithmically.

<!-- example: natsci/reference/delay/nicholson_equilibrium_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // The scale multiplies the equilibrium; production at or below death gives zero or a negative value, i.e. no positive equilibrium and extinction.
  for (double production : {0.25, 0.5, 1.0, 4.0, 20.0})
    std::cout << "production = " << production << "  N* = " << delay::nicholson_equilibrium(0.5, production, 3.0) << "\n";
}
```

Output

```text
production = 0.250000  N* = -2.079442
production = 0.500000  N* = 0.000000
production = 1.000000  N* = 2.079442
production = 4.000000  N* = 6.238325
production = 20.000000  N* = 11.066638
```
<!-- /example -->

### Example 3

The rate function evaluated at the returned density is zero.

<!-- example: natsci/reference/delay/nicholson_equilibrium_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/pluss.h>

#include <iomanip>
#include <iostream>

namespace delay = pluss::subsp::natsci::biology::population::delay;

int main() {
  std::cout << std::fixed << std::setprecision(6);
  // The rate vanishes at N* when the delayed density is N* as well.
  const double death = 0.3, production = 2.5, scale = 4.0;
  const double star = delay::nicholson_equilibrium(death, production, scale);
  const auto n = pluss::make_series({star});
  const auto rate = delay::nicholson_rate(n, n, death, production, scale).items<double>();
  std::cout << "N* = " << star << "  |rate| = " << std::abs(rate[0]) << "\n";
}
```

Output

```text
N* = 8.481054  |rate| = 0.000000
```
<!-- /example -->

## See Also

- [`delay::nicholson_rate`](nicholson_rate.md) is the rate that vanishes at this density.
- [`delay::integrate`](integrate.md) steps the model forward.
- [`delay::hutchinson_critical_delay`](hutchinson_critical_delay.md) is the stability threshold of the other classical delayed model.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hutchinson_critical_delay.html">
    <span class="label">Previous</span>
    <span class="title">hutchinson_critical_delay</span>
  </a>
  <a class="next-link" href="lambert_w0_complex.html">
    <span class="label">Next</span>
    <span class="title">lambert_w0_complex</span>
  </a>
</div>
<!-- apiref:nav:end -->
