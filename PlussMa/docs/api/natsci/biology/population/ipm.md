# Integral projection models

Integral projection models and integrodifference equations. A size-structured population with a continuous kernel is discretised by the midpoint rule on a mesh and analysed like a matrix model: the growth rate, stable size density, reproductive value, sensitivity and elasticity, the expected lifetime and net reproductive rate, and the asymptotic speed at which a population spreads in space.

```cpp
#include <pluss/ma.h>

namespace ipm = pluss::subsp::natsci::biology::population::ipm;
```

## Choosing a function

| Task | Function |
|---|---|
| A mesh for a size range | [`ipm::mesh`](ipm/mesh.md) |
| Discretise a kernel | [`ipm::discretize`](ipm/discretize.md) |
| Growth rate, stable density and elasticity | [`ipm::analyze`](ipm/analyze.md) |
| Expected lifetime by size | [`ipm::life_expectancy`](ipm/life_expectancy.md) |
| Offspring per lifetime | [`ipm::net_reproductive_rate`](ipm/net_reproductive_rate.md) |
| How fast a population spreads | [`ipm::spreading_speed`](ipm/spreading_speed.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

ipm/mesh
ipm/discretize
ipm/analyze
ipm/life_expectancy
ipm/net_reproductive_rate
ipm/spreading_speed
```
<!-- apiref:toctree:end -->
