# `lk::ln_partition_polyprotic`

[Back to Proton linkage](../linkage.md)

The logarithm of the proton partition function from cumulative protonation constants.

## Signature

```cpp
pluss::Series lk::ln_partition_polyprotic(
    const pluss::Series& log10_beta,
    const pluss::Series& ph);
```

## What It Does

For a molecule described by macroscopic cumulative protonation constants `beta_k` (`k = 1..n`), where `beta_k` is the equilibrium constant for adding `k` protons to the fully deprotonated form, the binding polynomial is

```{math}
Z(\mathrm{pH}) = 1 + \sum_{k=1}^{n} 10^{\log_{10} \beta_k - k\,\mathrm{pH}}.
```

The function returns `ln Z`, computed without overflow at extreme pH. Use it when the constants of a polyprotic acid are known as a whole, for instance phosphate, and the independent-site form of [`lk::ln_partition_independent`](ln_partition_independent.md) does not apply.

## Parameters

`log10_beta`
: The base-10 logarithms of the cumulative constants `[..., n]`, for `k = 1..n`.

`ph`
: pH `[...]`.

## Returns

A `Series` `[...]` of `ln Z`.

## Errors

None are raised.

## Practical Examples

### Example 1

A diprotic acid with `log10 beta = (9.0, 15.0)` against the direct logarithm of `1 + 10^(9 - pH) + 10^(15 - 2 pH)`.

<!-- example: natsci/reference/linkage/ln_partition_polyprotic_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto ph = pluss::make_series({2.0, 5.0, 7.5, 9.0, 12.0});
  const auto t1 = ph.neg().add(9.0).mul(std::log(10.0)).exp(), t2 = ph.mul(-2.0).add(15.0).mul(std::log(10.0)).exp();
  out.writeln("ln Z   =", lk::ln_partition_polyprotic(pluss::make_series({9.0, 15.0}), ph).items<double>());
  out.writeln("direct =", t1.add(t2).add(1.0).log().items<double>());
}
```

Output

```text
ln Z   = [25.32854, 11.60824, 3.51520, 0.69365, 0.00100]
direct = [25.32854, 11.60824, 3.51520, 0.69365, 0.00100]
```
<!-- /example -->

### Example 2

Phosphoric acid, pK 2.15, 7.20 and 12.35: the cumulative constants of the phosphate ion are `12.35, 19.55, 21.70`. At pH far below the first pK, `ln Z` follows `ln 10 (21.70 - 3 pH)`, and far above the last it tends to zero.

<!-- example: natsci/reference/linkage/ln_partition_polyprotic_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto log10_beta = pluss::make_series({12.35, 19.55, 21.70});
  const auto ph = pluss::make_series({-30.0, 2.15, 7.2, 12.35, 40.0});
  out.writeln("ln Z       =", lk::ln_partition_polyprotic(log10_beta, ph).items<double>());
  out.writeln("asymptote at pH -30 =", std::log(10.0) * (21.70 + 90.0));
}
```

Output

```text
ln Z       = [257.1988, 35.8076, 12.5515, 0.6932, 0.0000]
asymptote at pH -30 = 257.1988
```
<!-- /example -->

### Example 3

Lanes: two acids with different constants, each at its own pH, in one call.

<!-- example: natsci/reference/linkage/ln_partition_polyprotic_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto log10_beta = pluss::make_series({9.0, 15.0, 6.0, 10.0}).reshape({2, 2});
  const auto ph = pluss::make_series({7.0, 5.0});
  const auto z = lk::ln_partition_polyprotic(log10_beta, ph);
  out.writeln("shape =", z.sizes(), " ln Z =", z.items<double>());
  const auto first = lk::ln_partition_polyprotic(log10_beta.select(0, 0), pluss::make_series({7.0}));
  out.writeln("first lane alone =", first.items<double>());
}
```

Output

```text
shape = [2]  ln Z = [4.70953, 2.48491]
first lane alone = [4.70953]
```
<!-- /example -->

## See Also

- [`lk::ln_partition_independent`](ln_partition_independent.md) is the form for independent sites.
- [`lk::log10_apparent_constant`](log10_apparent_constant.md) takes `ln Z` of two states.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ln_partition_independent.html">
    <span class="label">Previous</span>
    <span class="title">ln_partition_independent</span>
  </a>
  <a class="next-link" href="log10_apparent_constant.html">
    <span class="label">Next</span>
    <span class="title">log10_apparent_constant</span>
  </a>
</div>
<!-- apiref:nav:end -->
