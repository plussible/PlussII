# Pathway thermodynamics

Thermodynamic limits on metabolic pathways. The max-min driving force of a pathway within concentration bounds, which says whether it can run forward and which steps are its bottlenecks, and flux balance in which every reaction obeys the second law.

```cpp
#include <pluss/ma.h>

namespace pth = pluss::subsp::natsci::biology::metabolism::pathway_thermodynamics;
```

## Choosing a function

| Task | Function |
|---|---|
| Can a pathway run forward | [`pth::max_min_driving_force`](pathway_thermodynamics/max_min_driving_force.md) |
| Flux balance with the second law | [`pth::thermodynamic_flux_balance`](pathway_thermodynamics/thermodynamic_flux_balance.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

pathway_thermodynamics/max_min_driving_force
pathway_thermodynamics/thermodynamic_flux_balance
```
<!-- apiref:toctree:end -->
