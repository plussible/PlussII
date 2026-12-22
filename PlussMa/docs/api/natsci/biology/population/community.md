# Community ecology

Community ecology and adaptive dynamics. Random community matrices and their stability (the spectral abscissa and the elliptic law), invasion growth rates of Lotka-Volterra communities, a chemostat with one limiting resource and its `R*` rule, and the first- and second-order analysis of invasion fitness: the selection gradient, singular strategies and their classification as convergence stable, evolutionarily stable or branching points.

```cpp
#include <pluss/ma.h>

namespace com = pluss::subsp::natsci::biology::population::community;
```

## Choosing a function

| Task | Function |
|---|---|
| Largest real part of the eigenvalues | [`com::spectral_abscissa`](community/spectral_abscissa.md) |
| Random community matrices | [`com::random_community`](community/random_community.md) |
| Can a species invade? | [`com::invasion_growth_rate`](community/invasion_growth_rate.md) |
| Chemostat rates for several consumers | [`com::chemostat_rate`](community/chemostat_rate.md) |
| Resource level a consumer needs | [`com::r_star`](community/r_star.md) |
| Direction of adaptive evolution | [`com::selection_gradient`](community/selection_gradient.md) |
| Classify a singular strategy | [`com::classify`](community/classify.md) |
| Find a singular strategy | [`com::singular_strategy`](community/singular_strategy.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

community/spectral_abscissa
community/random_community
community/invasion_growth_rate
community/chemostat_rate
community/r_star
community/selection_gradient
community/classify
community/singular_strategy
```
<!-- apiref:toctree:end -->
