# `com::r_star`

[Back to Community ecology](../community.md)

The resource level at which a consumer just balances its losses.

## Signature

```cpp
pluss::Series com::r_star(
    const pluss::Series& mu_max,
    const pluss::Series& half,
    const pluss::Series& mortality);
```

## What It Does

With Monod uptake the consumer's growth equals its loss at `R* = m K / (mu_max - m)`. The species with the lowest `R*` can persist at the lowest resource level and, competing for a single resource at equilibrium, excludes the others. It is negative when `mu_max < m`, which means no resource level supports the species.

## Parameters

`mu_max`
: Maximum uptake rates, any shape. Raising it lowers `R*`.

`half`
: Half-saturation constants `K`. Raising it raises `R*`.

`mortality`
: Loss rates `m`. Raising it raises `R*`.

## Returns

A `Series` of `R*` broadcast from the arguments.

## Errors

None are raised.

## Practical Examples

### Example 1

Three species compared: the species with the smallest `R*` wins.

<!-- example: natsci/reference/community/r_star_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto mu_max = pluss::make_series({1.0, 0.8, 1.5});
  const auto half = pluss::make_series({2.0, 1.0, 6.0});
  out.writeln("R* =", com::r_star(mu_max, half, pluss::make_series({0.2, 0.2, 0.2})).items<double>());
}
```

Output

```text
R* = [0.5000, 0.3333, 0.9231]
```
<!-- /example -->

### Example 2

The effect of mortality on one species: `R*` rises and diverges as `m` approaches `mu_max`.

<!-- example: natsci/reference/community/r_star_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto m = pluss::make_series({0.1, 0.4, 0.8, 0.95});
  const auto one = m.mul(0.0).add(1.0);
  out.writeln("m  =", m.items<double>());
  out.writeln("R* =", com::r_star(one, one.mul(2.0), m).items<double>());
}
```

Output

```text
m  = [0.1000, 0.4000, 0.8000, 0.9500]
R* = [0.2222, 1.3333, 8.0000, 38.0000]
```
<!-- /example -->

### Example 3

A species whose maximum uptake is below its mortality cannot persist: `R*` is negative.

<!-- example: natsci/reference/community/r_star_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  out.writeln("R* =", com::r_star(pluss::make_series({0.1}), pluss::make_series({2.0}), pluss::make_series({0.2})).items<double>());
}
```

Output

```text
R* = [-4.0000]
```
<!-- /example -->

## See Also

- [`com::chemostat_rate`](chemostat_rate.md) uses the same Monod uptake.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="chemostat_rate.html">
    <span class="label">Previous</span>
    <span class="title">chemostat_rate</span>
  </a>
  <a class="next-link" href="selection_gradient.html">
    <span class="label">Next</span>
    <span class="title">selection_gradient</span>
  </a>
</div>
<!-- apiref:nav:end -->
