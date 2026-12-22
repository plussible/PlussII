# `met::flux_variability`

[Back to Constraint-based metabolism](../constraint_based.md)

The range of every flux among the solutions that stay near the optimum.

## Signature

```cpp
met::Variability met::flux_variability(
    const met::Network& net,
    const pluss::Series& objective,
    double fraction = 1.0,
    const pluss::subsp::math::linprog::Options& opt = met::exact_options());
```

## What It Does

The optimum of [`met::flux_balance`](flux_balance.md) is usually not unique: parallel routes can share the flux in many ways. Flux variability analysis reports, for every reaction, the smallest and largest flux it can carry while the objective is at least `fraction` times its optimum. The `2r` linear programmes (a minimum and a maximum per reaction) are solved in one batched call. A reaction whose range is a single value is pinned by the optimum; one with a wide range is free.

`met::Variability` with fields:

| Field | Type | Meaning |
|---|---|---|
| `minimum` | `Series` `[r]` | The smallest flux of each reaction. |
| `maximum` | `Series` `[r]` | The largest flux of each reaction. |
| `optimum` | `Series` scalar | The optimum of the objective that the fraction applies to. |

## Parameters

`net`
: The network; its bounds must be vectors `[r]`.

`objective`
: The coefficients `c` that define the optimum.

`fraction`
: The share of the optimum that must be kept, from 0 to 1. At 1 only optimal solutions count; at 0 the full feasible range of each flux is reported.

`opt`
: Solver options, `pluss::subsp::math::linprog::Options`. The default is the exact simplex method, which gives vertex answers; set `method` to `pluss::subsp::math::linprog::Method::InteriorPoint` to trade exactness for throughput on many small lanes.

## Returns

`met::Variability`, see the fields above.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when `fraction` is outside `[0, 1]`, the bounds are not vectors, or the reference optimum cannot be found.

## Practical Examples

### Example 1

At the optimum 10 the uptake and the export are pinned, and the two routes each carry between 4 and 6.

<!-- example: natsci/reference/constraint_based/flux_variability_1.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // two metabolites A, B. R1: uptake -> A (0..10); R2, R3: two parallel A -> B (0..6 each); R4: export B -> (objective)
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 6.0, 6.0, 1000.0})};
  const auto export_flux = pluss::make_series({0.0, 0.0, 0.0, 1.0});
  const auto v = met::flux_variability(net, export_flux);
  out.writeln("minimum =", v.minimum.items<double>());
  out.writeln("maximum =", v.maximum.items<double>(), " optimum =", v.optimum.item<double>());
}
```

Output

```text
minimum = [10.0000, 4.0000, 4.0000, 10.0000]
maximum = [10.0000, 6.0000, 6.0000, 10.0000]  optimum = 10.0000
```
<!-- /example -->

### Example 2

Allowing the objective to fall to half its optimum: the uptake may be anywhere from 5 to 10, and a route may now be unused.

<!-- example: natsci/reference/constraint_based/flux_variability_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // two metabolites A, B. R1: uptake -> A (0..10); R2, R3: two parallel A -> B (0..6 each); R4: export B -> (objective)
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 6.0, 6.0, 1000.0})};
  const auto export_flux = pluss::make_series({0.0, 0.0, 0.0, 1.0});
  const auto v = met::flux_variability(net, export_flux, 0.5);
  out.writeln("minimum =", v.minimum.items<double>());
  out.writeln("maximum =", v.maximum.items<double>());
}
```

Output

```text
minimum = [5.0000, 0.0000, 0.0000, 5.0000]
maximum = [10.0000, 6.0000, 6.0000, 10.0000]
```
<!-- /example -->

### Example 3

A different objective: maximise the first route R2. It reaches 6; the second route and the uptake are then free over wider ranges.

<!-- example: natsci/reference/constraint_based/flux_variability_3.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // two metabolites A, B. R1: uptake -> A (0..10); R2, R3: two parallel A -> B (0..6 each); R4: export B -> (objective)
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 6.0, 6.0, 1000.0})};
  const auto export_flux = pluss::make_series({0.0, 0.0, 0.0, 1.0});
  const auto v = met::flux_variability(net, pluss::make_series({0.0, 1.0, 0.0, 0.0}));
  out.writeln("minimum =", v.minimum.items<double>());
  out.writeln("maximum =", v.maximum.items<double>(), " optimum =", v.optimum.item<double>());
}
```

Output

```text
minimum = [6.0000, 6.0000, 0.0000, 6.0000]
maximum = [10.0000, 6.0000, 4.0000, 10.0000]  optimum = 6.0000
```
<!-- /example -->

### Example 4

The widths of the ranges with `fraction = 0` are the full feasible ranges, which for a balanced network are the individual flux bounds tightened by the balances: the export is limited to 10 by the uptake.

<!-- example: natsci/reference/constraint_based/flux_variability_4.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // two metabolites A, B. R1: uptake -> A (0..10); R2, R3: two parallel A -> B (0..6 each); R4: export B -> (objective)
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 6.0, 6.0, 1000.0})};
  const auto export_flux = pluss::make_series({0.0, 0.0, 0.0, 1.0});
  const auto v = met::flux_variability(net, export_flux, 0.0);
  out.writeln("minimum =", v.minimum.items<double>());
  out.writeln("maximum =", v.maximum.items<double>());
}
```

Output

```text
minimum = [0.0000, 0.0000, 0.0000, 0.0000]
maximum = [10.0000, 6.0000, 6.0000, 10.0000]
```
<!-- /example -->

### Example 5

A fraction outside `[0, 1]` is rejected.

<!-- example: natsci/reference/constraint_based/flux_variability_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  // two metabolites A, B. R1: uptake -> A (0..10); R2, R3: two parallel A -> B (0..6 each); R4: export B -> (objective)
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 6.0, 6.0, 1000.0})};
  const auto export_flux = pluss::make_series({0.0, 0.0, 0.0, 1.0});
  try {
    met::flux_variability(net, export_flux, 1.5);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: flux_variability: fraction must lie in [0, 1]
```
<!-- /example -->

## See Also

- [`met::flux_balance`](flux_balance.md) finds one optimum.
- [`met::sample_fluxes`](sample_fluxes.md) describes the whole feasible set by samples.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="flux_balance.html">
    <span class="label">Previous</span>
    <span class="title">flux_balance</span>
  </a>
  <a class="next-link" href="single_knockouts.html">
    <span class="label">Next</span>
    <span class="title">single_knockouts</span>
  </a>
</div>
<!-- apiref:nav:end -->
