# Vital rates to projection

From individual data to a population projection. Survival, growth, fecundity and recruit-size models are fitted to one census interval of individual data, assembled into an integral projection kernel on a mesh, analysed for the growth rate and stable size density, and bootstrapped by resampling individuals to give the uncertainty of the growth rate.

```cpp
#include <pluss/ma.h>

namespace vr = pluss::subsp::natsci::biology::population::vital_rates;
```

## Choosing a function

| Task | Function |
|---|---|
| Fit the vital rates | [`vr::fit`](vital_rates/fit.md) |
| Build the projection matrices | [`vr::kernel`](vital_rates/kernel.md) |
| Growth rate of the fitted model | [`vr::analyze`](vital_rates/analyze.md) |
| Draw bootstrap indices | [`vr::resample`](vital_rates/resample.md) |
| Uncertainty of the growth rate | [`vr::bootstrap_lambda`](vital_rates/bootstrap_lambda.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

vital_rates/fit
vital_rates/kernel
vital_rates/analyze
vital_rates/resample
vital_rates/bootstrap_lambda
```
<!-- apiref:toctree:end -->
