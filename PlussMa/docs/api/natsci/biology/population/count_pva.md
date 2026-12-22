# Count-based viability analysis

Count-based population viability analysis with observation error. The log abundance is a Brownian motion with drift and variance, observed with Gaussian error. Census series with missing years are placed on a regular grid, the exact likelihood comes from a Kalman filter, the parameters from maximum likelihood, and the extinction risk from the first-passage probability averaged over the current abundance estimate.

```cpp
#include <pluss/ma.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
```

## Choosing a function

| Task | Function |
|---|---|
| Place irregular censuses on a regular grid | [`pva::to_grid`](count_pva/to_grid.md) |
| Likelihood of a census series | [`pva::loglik`](count_pva/loglik.md) |
| Estimate drift and variances | [`pva::fit`](count_pva/fit.md) |
| Risk of falling to a threshold within a horizon | [`pva::extinction_risk`](count_pva/extinction_risk.md) |
| Risk of ever falling to a threshold | [`pva::ultimate_extinction_risk`](count_pva/ultimate_extinction_risk.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

count_pva/to_grid
count_pva/loglik
count_pva/fit
count_pva/extinction_risk
count_pva/ultimate_extinction_risk
```
<!-- apiref:toctree:end -->
