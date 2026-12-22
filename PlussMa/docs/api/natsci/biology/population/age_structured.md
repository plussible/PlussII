# Age-structured populations

Continuous age structure: the McKendrick-von Foerster equation with births at age 0 and density-dependent mortality or fecundity, solved on a diagonal age-time grid. It gives time steps, simulations and trajectories, the population total and the births integral, and the linear theory of survivorship and the Euler-Lotka growth rate against which a simulation is checked.

```cpp
#include <pluss/ma.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
```

## Choosing a function

| Task | Function |
|---|---|
| Advance by one step | [`age::step`](age_structured/step.md) |
| Advance a number of steps | [`age::simulate`](age_structured/simulate.md) |
| Keep every step | [`age::trajectory`](age_structured/trajectory.md) |
| Population total | [`age::total`](age_structured/total.md) |
| Birth rate | [`age::births`](age_structured/births.md) |
| Survivorship from mortality | [`age::survivorship`](age_structured/survivorship.md) |
| Growth rate from mortality and fecundity | [`age::euler_lotka`](age_structured/euler_lotka.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

age_structured/total
age_structured/births
age_structured/survivorship
age_structured/step
age_structured/simulate
age_structured/trajectory
age_structured/euler_lotka
```
<!-- apiref:toctree:end -->
