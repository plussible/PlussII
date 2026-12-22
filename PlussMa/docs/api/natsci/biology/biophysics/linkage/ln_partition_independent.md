# `lk::ln_partition_independent`

[Back to Proton linkage](../linkage.md)

The logarithm of the proton partition function of independent sites.

## Signature

```cpp
pluss::Series lk::ln_partition_independent(
    const pluss::Series& counts,
    const pluss::Series& pka,
    const pluss::Series& ph);
```

## What It Does

A molecule with sites that bind protons independently, `n_g` sites of each type with intrinsic pK `p_g`, has the binding polynomial in the proton activity

```{math}
Z(\mathrm{pH}) = \prod_g \left(1 + 10^{p_g - \mathrm{pH}}\right)^{n_g}.
```

This function returns `ln Z`, computed stably. The derivative `-d ln Z / (ln 10 dpH)` is the mean number of bound protons. Two states of a molecule that interconvert have a pH-dependent equilibrium constant given by the ratio of their `Z` values: see [`lk::log10_apparent_constant`](log10_apparent_constant.md).

## Parameters

`counts`
: Number of sites of each type `[..., G]`.

`pka`
: Intrinsic pK of each site type `[..., G]` or `[G]`.

`ph`
: pH `[...]`.

## Returns

A `Series` `[...]` of `ln Z`.

## Errors

None are raised.

## Practical Examples

### Example 1

One site of pK 6.5 against the closed form `ln(1 + 10^(6.5 - pH))`.

<!-- example: natsci/reference/linkage/ln_partition_independent_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto ph = pluss::make_series({3.0, 5.0, 6.5, 8.0, 10.0});
  out.writeln("ln Z   =", lk::ln_partition_independent(pluss::make_series({1.0}), pluss::make_series({6.5}), ph).items<double>());
  out.writeln("closed =", ph.neg().add(6.5).mul(std::log(10.0)).exp().add(1.0).log().items<double>());
}
```

Output

```text
ln Z   = [8.05936, 3.48501, 0.69315, 0.03113, 0.00032]
closed = [8.05936, 3.48501, 0.69315, 0.03113, 0.00032]
```
<!-- /example -->

### Example 2

Two different sites, all four microstates enumerated: `Z = 1 + a + b + a b` with `a = 10^(5 - pH)` and `b = 10^(7 - pH)`.

<!-- example: natsci/reference/linkage/ln_partition_independent_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto ph = pluss::make_series({4.0, 6.0, 8.0});
  const auto a = ph.neg().add(5.0).mul(std::log(10.0)).exp(), b = ph.neg().add(7.0).mul(std::log(10.0)).exp();
  out.writeln("ln Z       =", lk::ln_partition_independent(pluss::make_series({1.0, 1.0}), pluss::make_series({5.0, 7.0}), ph).items<double>());
  out.writeln("enumerated =", a.add(b).add(a.mul(b)).add(1.0).log().items<double>());
}
```

Output

```text
ln Z       = [9.306650, 2.493205, 0.096310]
enumerated = [9.306650, 2.493205, 0.096310]
```
<!-- /example -->

### Example 3

The mean number of bound protons is `-d ln Z / (ln 10 dpH)`: the central difference of `ln Z` for two sites of pK 6 and one of pK 8 matches the sum of the protonated fractions.

<!-- example: natsci/reference/linkage/ln_partition_independent_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto counts = pluss::make_series({2.0, 1.0}), pka = pluss::make_series({6.0, 8.0});
  const auto ph = pluss::make_series({4.0, 6.0, 7.5, 9.0});
  const double h = 1e-5;
  const auto up = lk::ln_partition_independent(counts, pka, ph.add(h)), down = lk::ln_partition_independent(counts, pka, ph.sub(h));
  out.writeln("from ln Z =", down.sub(up).div(2.0 * h * std::log(10.0)).items<double>());
  const auto f = [&](double n, double p) { return ph.neg().add(p).mul(std::log(10.0)).neg().exp().add(1.0).reciprocal().mul(n); };
  out.writeln("closed    =", f(2.0, 6.0).add(f(1.0, 8.0)).items<double>());
}
```

Output

```text
from ln Z = [2.980098, 1.990099, 0.821054, 0.092907]
closed    = [2.980098, 1.990099, 0.821054, 0.092907]
```
<!-- /example -->

## See Also

- [`lk::ln_partition_polyprotic`](ln_partition_polyprotic.md) is the form for macroscopic constants.
- [`lk::log10_apparent_constant`](log10_apparent_constant.md) combines two of them.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="ln_partition_polyprotic.html">
    <span class="label">Next</span>
    <span class="title">ln_partition_polyprotic</span>
  </a>
</div>
<!-- apiref:nav:end -->
