# Enzyme progress-curve fitting

Fitting enzyme progress curves: the substrate concentration measured over time at several starting levels, fitted together for the Michaelis-Menten constants, with or without product inhibition, with confidence intervals.

```cpp
#include <pluss/ma.h>

namespace ef = pluss::subsp::natsci::biology::systems::enzyme_fitting;
```

## Choosing a function

| Task | Function |
|---|---|
| Starting values | [`ef::initial_guess`](enzyme_fitting/initial_guess.md) |
| Fit Vmax and Km | [`ef::fit_integrated`](enzyme_fitting/fit_integrated.md) |
| Fit with product inhibition | [`ef::fit_product_inhibition`](enzyme_fitting/fit_product_inhibition.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

enzyme_fitting/initial_guess
enzyme_fitting/fit_integrated
enzyme_fitting/fit_product_inhibition
```
<!-- apiref:toctree:end -->
