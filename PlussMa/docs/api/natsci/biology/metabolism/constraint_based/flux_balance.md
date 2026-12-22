# `met::flux_balance`

[Back to Constraint-based metabolism](../constraint_based.md)

The flux distribution that maximises a linear objective at steady state.

## Signature

```cpp
met::Solution met::flux_balance(
    const met::Network& net,
    const pluss::Series& objective,
    const pluss::subsp::math::linprog::Options& opt = met::exact_options(),
    const met::Solution* warm = nullptr);
```

## What It Does

Flux balance analysis: among all flux vectors with every internal metabolite balanced, `S v = 0`, and every flux within its bounds, find the one that maximises `c^T v`, typically the flux through a biomass or export reaction. It is one linear programme. The `objective` can carry lanes, `[K, r]`, and so can the bounds `[K, r]`: all lanes are solved in one batched call that shares `S`, which is how medium changes and sweeps are run. A `warm` solution from a related problem starts the simplex from its optimal basis.

`met::Network` with fields:

| Field | Type | Meaning |
|---|---|---|
| `stoichiometry` | `Series` `[m, r]` | Net production of each of `m` metabolites by each of `r` reactions; the steady state is `S v = 0`. |
| `lower`, `upper` | `Series` `[r]` | Flux bounds; a reversible reaction has a negative lower bound, an irreversible one starts at 0. Lanes `[..., r]` give one bound set per lane. |
| `reactions` | `std::vector<std::string>` | Optional reaction names. |
| `metabolites` | `std::vector<std::string>` | Optional metabolite names. |

`met::Solution` with fields:

| Field | Type | Meaning |
|---|---|---|
| `flux` | `Series` `[..., r]` | The optimal flux vector. |
| `objective` | `Series` `[...]` | The maximised value of `c^T v`. |
| `status` | `Series` `[...]` | 0 when the optimum is proven, 4 when it is certified to within the solver accuracy; other values mean no optimum was found (1 infeasible, 2 unbounded, 3 iteration limit). |
| `shadow_price` | `Series` `[..., m]` | The dual value of each metabolite balance: how the objective responds to a source or sink of that metabolite. |
| `basis`, `at_upper` | `std::vector` | The optimal simplex basis of each lane; it warm-starts related problems through `warm`. |

## Parameters

`net`
: The network and its bounds.

`objective`
: The coefficients `c` of the flux combination to maximise, `[r]` or `[K, r]`. A negative coefficient minimises that flux.

`opt`
: Solver options, `pluss::subsp::math::linprog::Options`. The default is the exact simplex method, which gives vertex answers; set `method` to `pluss::subsp::math::linprog::Method::InteriorPoint` to trade exactness for throughput on many small lanes.

`warm`
: A solution of a problem with the same network; only the bounds or the objective may differ. It speeds up sweeps and changes no answer.

## Returns

`met::Solution` with fields:

| Field | Type | Meaning |
|---|---|---|
| `flux` | `Series` `[..., r]` | The optimal flux vector. |
| `objective` | `Series` `[...]` | The maximised value of `c^T v`. |
| `status` | `Series` `[...]` | 0 when the optimum is proven, 4 when it is certified to within the solver accuracy; other values mean no optimum was found (1 infeasible, 2 unbounded, 3 iteration limit). |
| `shadow_price` | `Series` `[..., m]` | The dual value of each metabolite balance: how the objective responds to a source or sink of that metabolite. |
| `basis`, `at_upper` | `std::vector` | The optimal simplex basis of each lane; it warm-starts related problems through `warm`. |

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the stoichiometry is not `[m, r]`, a bound vector does not have `r` entries, or a lower bound exceeds its upper bound. An infeasible or unbounded problem is reported through `status`, not raised.

## Practical Examples

### Example 1

Two parallel routes from uptake to export. Uptake is limited to 10 and the export can carry all of it: the optimum is 10, split between the routes at an optimal vertex. The shadow prices are the dual values of the two balances; both have magnitude 1, since one more unit of export needs one more unit of each balance.

<!-- example: natsci/reference/constraint_based/flux_balance_1.cpp -->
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
  const auto s = met::flux_balance(net, export_flux);
  out.writeln("flux =", s.flux.items<double>());
  out.writeln("objective =", s.objective.item<double>(), " status =", s.status.item<double>());
  out.writeln("shadow prices =", s.shadow_price.items<double>());
}
```

Output

```text
flux = [10.0000, 6.0000, 4.0000, 10.0000]
objective = 10.0000  status = 0.0000
shadow prices = [-1.0000, -1.0000]
```
<!-- /example -->

### Example 2

Other objectives: maximise the flux through R2 alone (limited by its bound 6), maximise the negative of it (so minimise R2: 0), and maximise R2 + R3 (limited by the uptake, 10).

<!-- example: natsci/reference/constraint_based/flux_balance_2.cpp -->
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
  for (const auto &c : {pluss::make_series({0.0, 1.0, 0.0, 0.0}), pluss::make_series({0.0, -1.0, 0.0, 0.0}), pluss::make_series({0.0, 1.0, 1.0, 0.0})}) {
    const auto s = met::flux_balance(net, c);
    out.writeln("objective =", c.items<double>(), " optimum =", s.objective.item<double>(), " flux =", s.flux.items<double>());
  }
}
```

Output

```text
objective = [0.0000, 1.0000, 0.0000, 0.0000]  optimum = 6.0000  flux = [6.0000, 6.0000, 0.0000, 6.0000]
objective = [0.0000, -1.0000, 0.0000, 0.0000]  optimum = 0.0000  flux = [0.0000, 0.0000, 0.0000, 0.0000]
objective = [0.0000, 1.0000, 1.0000, 0.0000]  optimum = 10.0000  flux = [10.0000, 6.0000, 4.0000, 10.0000]
```
<!-- /example -->

### Example 3

Lanes: four uptake limits at once, with bounds `[4, 4]` and objectives `[4, 4]`. The export rises with the uptake until the two routes (6 + 6) saturate at 12.

<!-- example: natsci/reference/constraint_based/flux_balance_3.cpp -->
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
  const auto uptake = pluss::make_series({2.0, 5.0, 10.0, 20.0});
  const auto upper = net.upper.unsqueeze(0).expand({4, 4}).contiguous();
  const auto limit = pluss::make_series({1.0, 0.0, 0.0, 0.0}).unsqueeze(0);
  const met::Network lanes{.stoichiometry = stoich, .lower = net.lower.unsqueeze(0).expand({4, 4}).contiguous(), .upper = upper.mul(limit.neg().add(1.0)).add(uptake.unsqueeze(-1).mul(limit))};
  const auto s = met::flux_balance(lanes, export_flux.unsqueeze(0).expand({4, 4}).contiguous());
  out.writeln("uptake limit =", uptake.items<double>());
  out.writeln("optimum      =", s.objective.items<double>());
}
```

Output

```text
uptake limit = [2.0000, 5.0000, 10.0000, 20.0000]
optimum      = [2.0000, 5.0000, 10.0000, 12.0000]
```
<!-- /example -->

### Example 4

A problem with no feasible flux: the export is forced to at least 20 while the uptake is at most 10. The status says so (1 means infeasible).

<!-- example: natsci/reference/constraint_based/flux_balance_4.cpp -->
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
  const met::Network forced{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 20.0}), .upper = net.upper};
  const auto s = met::flux_balance(forced, export_flux);
  out.writeln("status =", s.status.item<double>());
}
```

Output

```text
status = 1.0000
```
<!-- /example -->

### Example 5

Warm start and solver choice: solving a changed problem from the previous optimal basis gives the same optimum as a cold start, and the interior-point method agrees to its accuracy.

<!-- example: natsci/reference/constraint_based/flux_balance_5.cpp -->
```cpp
#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  namespace lp = pluss::subsp::math::linprog;
  // two metabolites A, B. R1: uptake -> A (0..10); R2, R3: two parallel A -> B (0..6 each); R4: export B -> (objective)
  const auto stoich = pluss::make_series({1.0, -1.0, -1.0, 0.0,   0.0, 1.0, 1.0, -1.0}).reshape({2, 4});
  const met::Network net{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 0.0, 0.0, 0.0}), .upper = pluss::make_series({10.0, 6.0, 6.0, 1000.0})};
  const auto export_flux = pluss::make_series({0.0, 0.0, 0.0, 1.0});
  const auto base = met::flux_balance(net, export_flux);
  const met::Network tighter{.stoichiometry = stoich, .lower = net.lower, .upper = pluss::make_series({7.0, 6.0, 6.0, 1000.0})};
  const auto warm = met::flux_balance(tighter, export_flux, met::exact_options(), &base);
  const auto cold = met::flux_balance(tighter, export_flux);
  out.writeln("warm =", warm.objective.item<double>(), " cold =", cold.objective.item<double>());
  lp::Options ipm;
  ipm.method = lp::Method::InteriorPoint;
  out.writeln("interior point error =", met::flux_balance(net, export_flux, ipm).objective.sub(10.0).abs().item<double>());
}
```

Output

```text
warm = 7.00e+00  cold = 7.00e+00
interior point error = 2.31e-10
```
<!-- /example -->

### Example 6

A lower bound above its upper bound is rejected.

<!-- example: natsci/reference/constraint_based/flux_balance_6.cpp -->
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
  const met::Network bad{.stoichiometry = stoich, .lower = pluss::make_series({0.0, 8.0, 0.0, 0.0}), .upper = net.upper};
  try {
    met::flux_balance(bad, export_flux);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
```

Output

```text
natsci: metabolism: lower bound exceeds upper bound
```
<!-- /example -->

## See Also

- [`met::flux_variability`](flux_variability.md) gives the range of every flux at the optimum.
- [`met::single_knockouts`](single_knockouts.md) repeats it with each reaction removed.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="flux_variability.html">
    <span class="label">Next</span>
    <span class="title">flux_variability</span>
  </a>
</div>
<!-- apiref:nav:end -->
