# `met::single_knockouts`

[Back to Constraint-based metabolism](../constraint_based.md)

The optimum after removing each reaction in turn.

## Signature

```cpp
met::Knockout met::single_knockouts(
    const met::Network& net,
    const pluss::Series& objective,
    const pluss::subsp::math::linprog::Options& opt = met::exact_options());
```

## What It Does

Forces each reaction in turn to zero flux, one lane per reaction, and solves all `r` problems in one batched call warm-started from the wild-type optimum. A reaction whose removal drops the optimum to zero is essential; one whose removal leaves it unchanged is redundant, because another route carries the flux. A lane with no feasible flux is reported as lethal, with objective 0.

`met::Knockout` with fields:

| Field | Type | Meaning |
|---|---|---|
| `objective` | `Series` `[r]` | The optimum with each reaction removed; 0 when none is feasible. |
| `status` | `Series` `[r]` | The solver status of each lane, as in [`met::flux_balance`](flux_balance.md). |
| `ratio` | `Series` `[r]` | The optimum with the reaction removed divided by the optimum of the full network. |

## Parameters

`net`
: The network.

`objective`
: The coefficients `c` of the objective.

`opt`
: Solver options, `pluss::subsp::math::linprog::Options`. The default is the exact simplex method, which gives vertex answers; set `method` to `pluss::subsp::math::linprog::Method::InteriorPoint` to trade exactness for throughput on many small lanes.

## Returns

`met::Knockout`, see the fields above.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the network is invalid; see [`met::flux_balance`](flux_balance.md).

## Practical Examples

### Example 1

Each reaction of the two-route network removed in turn. The uptake and export are essential (ratio 0); removing one route leaves the other at its bound 6 (ratio 0.6).

<!-- example: natsci/reference/constraint_based/single_knockouts_1.cpp -->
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
  const auto k = met::single_knockouts(net, export_flux);
  out.writeln("optimum   =", k.objective.items<double>());
  out.writeln("ratio     =", k.ratio.items<double>());
  out.writeln("status    =", k.status.items<double>());
}
```

Output

```text
optimum   = [0.0000, 6.0000, 6.0000, 0.0000]
ratio     = [0.0000, 0.6000, 0.6000, 0.0000]
status    = [0.0000, 0.0000, 0.0000, 0.0000]
```
<!-- /example -->

### Example 2

When each route can carry the whole uptake, either one can be lost: the routes become redundant and only the uptake and the export are essential.

<!-- example: natsci/reference/constraint_based/single_knockouts_2.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network wide{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 10.0, 10.0, 1000.0})};
  const auto k = met::single_knockouts(wide, pluss::make_series({0.0, 0.0, 0.0, 1.0}));
  out.writeln("ratio     =", k.ratio.items<double>());
  out.writeln("essential reactions =", k.ratio.lt(1e-6).sum().item<double>());
}
```

Output

```text
ratio     = [0.0000, 1.0000, 1.0000, 0.0000]
essential reactions = 2.0000
```
<!-- /example -->

### Example 3

A different objective changes what is essential: maximising the flux of the second route, only its own removal, the uptake and the export matter, and the first route is irrelevant (ratio 1).

<!-- example: natsci/reference/constraint_based/single_knockouts_3.cpp -->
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
  const auto k = met::single_knockouts(net, pluss::make_series({0.0, 0.0, 1.0, 0.0}));
  out.writeln("wild type optimum =", met::flux_balance(net, pluss::make_series({0.0, 0.0, 1.0, 0.0})).objective.item<double>());
  out.writeln("ratio             =", k.ratio.items<double>());
}
```

Output

```text
wild type optimum = 6.0000
ratio             = [0.0000, 1.0000, 0.0000, 0.0000]
```
<!-- /example -->

## See Also

- [`met::flux_balance`](flux_balance.md) gives the wild-type optimum.
- [`met::flux_variability`](flux_variability.md) shows which reactions the optimum pins.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="flux_variability.html">
    <span class="label">Previous</span>
    <span class="title">flux_variability</span>
  </a>
  <a class="next-link" href="elementary_modes.html">
    <span class="label">Next</span>
    <span class="title">elementary_modes</span>
  </a>
</div>
<!-- apiref:nav:end -->
