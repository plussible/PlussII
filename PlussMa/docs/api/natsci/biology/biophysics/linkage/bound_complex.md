# `lk::bound_complex`

[Back to Proton linkage](../linkage.md)

The concentration of a one-to-one complex when the ligand is depleted.

## Signature

```cpp
pluss::Series lk::bound_complex(
    const pluss::Series& receptor_total,
    const pluss::Series& ligand_total,
    const pluss::Series& log10_k_app);
```

## What It Does

Exact one-to-one binding at a fixed pH, with the receptor and ligand both depleted by the complex. With the association constant `K = 10^log10_k_app` and `Kd = 1 / K`, the complex solves the quadratic of mass action,

```{math}
[RL] = \frac{2 R_t L_t}{R_t + L_t + K_d + \sqrt{(R_t + L_t + K_d)^2 - 4 R_t L_t}}.
```

Pair it with [`lk::log10_apparent_constant`](log10_apparent_constant.md) to find the complex at each pH of a linked equilibrium.

## Parameters

`receptor_total`, `ligand_total`
: Total concentrations, not negative.

`log10_k_app`
: Base-10 logarithm of the association constant, in the inverse of the concentration unit.

## Returns

A `Series` of complex concentrations, in the unit of the totals.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when a total is negative.

## Practical Examples

### Example 1

Equal totals of 1 and `Kd = 1`: `[RL] = (3 - sqrt(5)) / 2`.

<!-- example: natsci/reference/linkage/bound_complex_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  out.writeln("complex =", lk::bound_complex(pluss::make_series({1.0}), pluss::make_series({1.0}), pluss::make_series({0.0})).items<double>(), " closed =", (3.0 - std::sqrt(5.0)) / 2.0);
}
```

Output

```text
complex = [0.381966]  closed = 0.381966
```
<!-- /example -->

### Example 2

A titration with a tight constant (`Kd = 1e-6`) and a receptor of 1: the complex follows the ligand until the receptor is saturated.

<!-- example: natsci/reference/linkage/bound_complex_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto ligand = pluss::make_series({0.1, 0.5, 0.9, 1.0, 1.1, 2.0, 10.0});
  out.writeln("ligand  =", ligand.items<double>());
  out.writeln("complex =", lk::bound_complex(pluss::make_series({1.0}).expand({7}), ligand, pluss::make_series({6.0}).expand({7})).items<double>());
}
```

Output

```text
ligand  = [0.10000, 0.50000, 0.90000, 1.00000, 1.10000, 2.00000, 10.00000]
complex = [0.10000, 0.50000, 0.89999, 0.99900, 0.99999, 1.00000, 1.00000]
```
<!-- /example -->

### Example 3

Chained with the linkage: the proton-releasing binding of [`lk::log10_apparent_constant`](log10_apparent_constant.md), at `1e-6` receptor and ligand. Binding is weak at low pH and strong at high pH.

<!-- example: natsci/reference/linkage/bound_complex_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  const auto one = pluss::make_series({1.0});
  const auto ph = pluss::make_series({3.0, 5.0, 7.0, 9.0});
  const auto k = lk::log10_apparent_constant(pluss::make_series({8.0}), lk::ln_partition_independent(one, pluss::make_series({4.0}), ph), lk::ln_partition_independent(one, pluss::make_series({7.0}), ph));
  const auto total = ph.mul(0.0).add(1e-6);
  out.writeln("pH          =", ph.items<double>());
  out.writeln("log10 K_app =", k.items<double>());
  out.writeln("complex     =", lk::bound_complex(total, total, k).items<double>());
}
```

Output

```text
pH          = [3.000e+00, 5.000e+00, 7.000e+00, 9.000e+00]
log10 K_app = [5.041e+00, 6.037e+00, 7.699e+00, 7.996e+00]
complex     = [9.090e-08, 3.966e-07, 8.683e-07, 9.044e-07]
```
<!-- /example -->

### Example 4

A negative total is rejected.

<!-- example: natsci/reference/linkage/bound_complex_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace lk = pluss::subsp::natsci::biology::biophysics::linkage;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  try {
    lk::bound_complex(pluss::make_series({1.0}), pluss::make_series({-0.5}), pluss::make_series({6.0}));
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: receptor_ligand: ligand total must be non-negative
```
<!-- /example -->

## See Also

- [`lk::log10_apparent_constant`](log10_apparent_constant.md) gives the constant at a pH.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="log10_apparent_constant.html">
    <span class="label">Previous</span>
    <span class="title">log10_apparent_constant</span>
  </a>
</div>
<!-- apiref:nav:end -->
