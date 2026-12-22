# Constraint-based metabolism

Constraint-based analysis of a metabolic network at steady state, `S v = 0` with flux bounds: the flux distribution that maximises an objective, the range of each flux among near-optimal solutions, the effect of removing each reaction, the elementary flux modes, and uniform samples of the feasible fluxes.

```cpp
#include <pluss/ma.h>

namespace met = pluss::subsp::natsci::biology::metabolism;
```

## Choosing a function

| Task | Function |
|---|---|
| Optimal flux distribution | [`met::flux_balance`](constraint_based/flux_balance.md) |
| Range of each flux | [`met::flux_variability`](constraint_based/flux_variability.md) |
| Which reactions are essential | [`met::single_knockouts`](constraint_based/single_knockouts.md) |
| Minimal flux patterns | [`met::elementary_modes`](constraint_based/elementary_modes.md) |
| Samples of the feasible fluxes | [`met::sample_fluxes`](constraint_based/sample_fluxes.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

constraint_based/flux_balance
constraint_based/flux_variability
constraint_based/single_knockouts
constraint_based/elementary_modes
constraint_based/sample_fluxes
```
<!-- apiref:toctree:end -->
