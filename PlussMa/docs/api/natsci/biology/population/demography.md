# Demography

Quantities built on matrix population models beyond the dominant eigenpair: lifetimes and the net reproductive rate, the damping ratio, transient amplification, the Euler-Lotka life table, a decomposition of growth-rate differences, derivatives of the growth rate with respect to parameters, and growth and extinction risk in a random environment.

```cpp
#include <pluss/ma.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
```

## Choosing a function

| Task | Function |
|---|---|
| Expected lifetime and its variance | [`demo::fundamental_matrix`](demography/fundamental_matrix.md) |
| Offspring per individual over a lifetime | [`demo::net_reproductive_rate`](demography/net_reproductive_rate.md) |
| Speed of convergence to the stable distribution | [`demo::damping_ratio`](demography/damping_ratio.md) |
| Growth rate and age structure from a life table | [`demo::life_table`](demography/life_table.md) |
| Explain a difference in growth rates | [`demo::ltre_fixed`](demography/ltre_fixed.md) |
| Approximate growth rate in a random environment | [`demo::tuljapurkar`](demography/tuljapurkar.md) |
| Simulate growth rate in a random environment | [`demo::simulate_growth`](demography/simulate_growth.md) |
| Cumulative risk of falling to a threshold | [`demo::quasi_extinction_probability`](demography/quasi_extinction_probability.md) |
| Transient growth | [`demo::amplification`](demography/amplification.md) |
| Derivative of the growth rate with respect to parameters | [`demo::lambda_gradient`](demography/lambda_gradient.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

demography/fundamental_matrix
demography/net_reproductive_rate
demography/damping_ratio
demography/life_table
demography/ltre_fixed
demography/tuljapurkar
demography/simulate_growth
demography/quasi_extinction_probability
demography/amplification
demography/lambda_gradient
```
<!-- apiref:toctree:end -->
